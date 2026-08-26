#include "vmcb.h"

extern "C" void getsgdt(KDESCRIPTOR* descriptor);
extern "C" void getsidt(KDESCRIPTOR* descriptor);
extern "C" void getstr(UINT16* descriptor);
extern "C" void getsldt(UINT16* descriptor);

//Virtual Machine Control Block
//on dois remplir la premiere "page de 0x0 a 0x3FF" qui vas contenir la controle State area 
//La controle state area vas permettre de creer des interruption pour recuperer ce quon veut
//Par exemple, on peut intercepter les lectures et ecritures sur les registres de controle CR0, CR3 et CR4 pour controler le comportement du guest
//Ensuite, on rempli la partie "State Save Area" qui vas permettre de sauvegarder l'etat du guest lors d'un VMEXIT
//L'etat du guest ca veut dire tout les regitres actuel que windows utilise car ils sont mis a zero lorsquon switch vers l'host

//15.5 VMRUN Instruction

//The VMRUN instruction is the cornerstone of SVM.VMRUN takes, as a single argument, the
//physical address of a 4KB - aligned page, the virtual machine control block(VMCB), which describes a
//virtual machine(guest) to be executed.The VMCB contains :

//• a list of instructions or events in the guest(e.g., write to CR3) to intercept,
//• various control bits that specify the execution environment of the guest or that indicate special
//	actions to be taken before running guest code, and
//• guest processor state(such as control registers, etc.).

//Note that VMRUN is not supported inside the SMM handler and the behavior is undefined.



SEGMENT_DESCRIPTOR* GetSegDescriptor(USHORT selector,uintptr_t base)
{
	int index = selector >> 3;
	return (SEGMENT_DESCRIPTOR*)(base + (index * 8));
}


void vmcb::Vmcb(PVMCB ptr_vmcb, PCONTEXT context,ULONG cpu_index)
{
	PVMCB_CONTROL_AREA vmcb_control = &ptr_vmcb->ControlArea;
	log("[VMCB In vmcb]");
	
	
	vmcb_control->GuestAsid = 1;
	vmcb_control->MsrpmBasePa = MmGetPhysicalAddress(GlobalAllocation::MsrPermissionMap[cpu_index]).QuadPart;//Disable Msr interception, all is writen in page of 8kb
	vmcb_control->InterceptMisc1 = SVM_INTERCEPT_MISC1_CPUID;//(1 << 18)
	vmcb_control->InterceptMisc2 = SVM_INTERCEPT_MISC2_VMRUN;//(1 << 0)
	vmcb_control->EventInj = 13 | 3 << 8 | 1 << 11 | 1 << 31;//That will be useful for to exec a #GP to avoid guest make a try virtualization  
	//vmcb_control->IopmBasePa = (1 << 0);

	//Perf issue
	//vmcb_control->TlbControl = 1;
	//vmcb_control->InterceptCrRead = (1UL << 2) | (1UL << 3) | (1UL << 4) | (1UL << 0);
	//vmcb_control->InterceptCrWrite = (1UL << 2) | SVM_INTERCEPT_CR_WRITES_CR3 | (1UL << 4) | (1UL << 0);

	



	PVMCB_STATE_SAVE_AREA vmcb_save = &ptr_vmcb->StateSaveArea;

	//State register
	vmcb_save->Rflags = context->EFlags;

	//Extended Feature Enable Register
	vmcb_save->Efer = __readmsr(IA32_MSR_EFER);

	//Descriptor table
	KDESCRIPTOR gdtr = {};
	KDESCRIPTOR idtr = {};
	getsgdt(&gdtr);//Asm func
	getsidt(&idtr);//Asm func
	vmcb_save->GdtrBase = (UINT64)gdtr.Base;
	vmcb_save->GdtrLimit = gdtr.Limit;
	vmcb_save->IdtrBase = (UINT64)idtr.Base;
	vmcb_save->IdtrLimit = idtr.Limit;
	
	UINT16 Trselector = 0;
	UINT16 Sldtselector = 0;
	getstr(&Trselector);
	getsldt(&Sldtselector);

	auto SegTr = GetSegDescriptor(Trselector, (UINT64)gdtr.Base);
	vmcb_save->TrSelector = Trselector;
	vmcb_save->TrBase = SegTr->Fields.BaseLow | SegTr->Fields.BaseMiddle << 16 | SegTr->Fields.BaseHigh << 24 | (UINT64)(*(UINT32*)(SegTr + 1)) << 32;//deref and + 1 cuz 64bit long mode
	vmcb_save->TrLimit = SegTr->Fields.LimitLow | (SegTr->Fields.LimitHigh << 16);
	auto Trlow = SegTr->Fields.Type | SegTr->Fields.System << 4 | SegTr->Fields.Dpl << 5 | SegTr->Fields.Present << 7;
	auto TrHigh = SegTr->Fields.Avl << 8 | SegTr->Fields.LongMode << 9 | SegTr->Fields.DefaultBit << 10 | SegTr->Fields.Granularity << 11;
	vmcb_save->TrAttrib = Trlow | TrHigh;


	auto SegSldt = GetSegDescriptor(Sldtselector, (UINT64)gdtr.Base);
	vmcb_save->LdtrSelector = Sldtselector;
	vmcb_save->LdtrBase = SegSldt->Fields.BaseLow | (SegSldt->Fields.BaseMiddle << 16) | (SegSldt->Fields.BaseHigh << 24);
	vmcb_save->LdtrLimit = SegSldt->Fields.LimitLow | (SegSldt->Fields.LimitHigh << 16);
	auto Ldtrlow = SegSldt->Fields.Type | SegSldt->Fields.System << 4 | SegSldt->Fields.Dpl << 5 | SegSldt->Fields.Present << 7;
	auto LdtrHigh = SegSldt->Fields.Avl << 8 | SegSldt->Fields.LongMode << 9 | SegSldt->Fields.DefaultBit << 10 | SegSldt->Fields.Granularity << 11;
	vmcb_save->LdtrAttrib = Ldtrlow | LdtrHigh;

	//Segments
	
	//CS
	auto SegCs = GetSegDescriptor(context->SegCs,(UINT64)gdtr.Base);
	vmcb_save->CsSelector = context->SegCs;
	vmcb_save->CsBase = SegCs->Fields.BaseLow | (SegCs->Fields.BaseMiddle << 16) |( SegCs->Fields.BaseHigh << 24);
	vmcb_save->CsLimit = SegCs->Fields.LimitLow | (SegCs->Fields.LimitHigh << 16);
	auto Cslow = SegCs->Fields.Type | SegCs->Fields.System <<  4 | SegCs->Fields.Dpl << 5 | SegCs->Fields.Present << 7;
	auto CsHigh = SegCs->Fields.Avl << 8 | SegCs->Fields.LongMode <<  9 | SegCs->Fields.DefaultBit << 10 | SegCs->Fields.Granularity << 11;
	vmcb_save->CsAttrib = Cslow | CsHigh;

	//DS
	auto SegDs = GetSegDescriptor(context->SegDs,(UINT64)gdtr.Base);
	vmcb_save->DsSelector = context->SegDs;
	vmcb_save->DsBase = SegDs->Fields.BaseLow | (SegDs->Fields.BaseMiddle << 16) | (SegDs->Fields.BaseHigh << 24);
	vmcb_save->DsLimit = SegDs->Fields.LimitLow | (SegDs->Fields.LimitHigh << 16);
	auto Dslow = SegDs->Fields.Type | SegDs->Fields.System << 4 | SegDs->Fields.Dpl << 5 | SegDs->Fields.Present << 7;
	auto DsHigh = SegDs->Fields.Avl << 8 | SegDs->Fields.LongMode << 9 | SegDs->Fields.DefaultBit << 10 | SegDs->Fields.Granularity << 11;
	vmcb_save->DsAttrib = Dslow | DsHigh;

	//ES
	auto SegEs = GetSegDescriptor(context->SegEs, (UINT64)gdtr.Base);
	vmcb_save->EsSelector = context->SegEs;
	vmcb_save->EsBase = SegEs->Fields.BaseLow | (SegEs->Fields.BaseMiddle << 16) | (SegEs->Fields.BaseHigh << 24);
	vmcb_save->EsLimit = SegEs->Fields.LimitLow | (SegEs->Fields.LimitHigh << 16);
	auto Eslow = SegEs->Fields.Type | SegEs->Fields.System << 4 | SegEs->Fields.Dpl << 5 | SegEs->Fields.Present << 7;
	auto EsHigh = SegEs->Fields.Avl << 8 | SegEs->Fields.LongMode << 9 | SegEs->Fields.DefaultBit << 10 | SegEs->Fields.Granularity << 11;
	vmcb_save->EsAttrib = Eslow | EsHigh;

	//FS
	auto SegFs = GetSegDescriptor(context->SegFs,(UINT64)gdtr.Base);
	vmcb_save->FsSelector = context->SegFs;
	vmcb_save->FsBase = __readmsr(0xC0000100);//Need to use msr because base cannot be find in gdt
	vmcb_save->FsLimit = SegFs->Fields.LimitLow | (SegFs->Fields.LimitHigh << 16);
	auto Fslow = SegFs->Fields.Type | SegFs->Fields.System << 4 | SegFs->Fields.Dpl << 5 | SegFs->Fields.Present << 7;
	auto FsHigh = SegFs->Fields.Avl << 8 | SegFs->Fields.LongMode << 9 | SegFs->Fields.DefaultBit << 10 | SegFs->Fields.Granularity << 11;
	vmcb_save->FsAttrib = Fslow | FsHigh;

	//GS
	auto SegGs = GetSegDescriptor(context->SegGs,(UINT64)gdtr.Base);
	vmcb_save->GsSelector = context->SegGs;
	vmcb_save->GsBase = __readmsr(0xC0000101);//Need to use msr because base cannot be find in gdt
	vmcb_save->GsLimit = SegGs->Fields.LimitLow | (SegGs->Fields.LimitHigh << 16);
	auto Gslow = SegGs->Fields.Type | SegGs->Fields.System << 4 | SegGs->Fields.Dpl << 5 | SegGs->Fields.Present << 7;
	auto GsHigh = SegGs->Fields.Avl << 8 | SegGs->Fields.LongMode << 9 | SegGs->Fields.DefaultBit << 10 | SegGs->Fields.Granularity << 11;
	vmcb_save->GsAttrib = Gslow | GsHigh;

	//SS
	auto SegSs = GetSegDescriptor(context->SegSs,(UINT64)gdtr.Base);
	vmcb_save->SsSelector = context->SegSs;
	vmcb_save->SsBase = SegSs->Fields.BaseLow | (SegSs->Fields.BaseMiddle << 16) | (SegSs->Fields.BaseHigh << 24);
	vmcb_save->SsLimit = SegSs->Fields.LimitLow | (SegSs->Fields.LimitHigh << 16);
	auto Sslow = SegSs->Fields.Type | SegSs->Fields.System << 4 | SegSs->Fields.Dpl << 5 | SegSs->Fields.Present << 7;
	auto SsHigh = SegSs->Fields.Avl << 8 | SegSs->Fields.LongMode << 9 | SegSs->Fields.DefaultBit << 10 | SegSs->Fields.Granularity << 11;
	vmcb_save->SsAttrib = Sslow | SsHigh;


	//control register
	vmcb_save->Cr0 = __readcr0();
	vmcb_save->Cr2 = __readcr2();
	vmcb_save->Cr3 = __readcr3();
	vmcb_save->Cr4 = __readcr4();

	//register
	vmcb_save->Rax = context->Rax;
	vmcb_save->Rsp = context->Rsp;
	vmcb_save->Rip = context->Rip;

	//Debug Register
	vmcb_save->Dr6 = context->Dr6;
	vmcb_save->Dr7 = context->Dr7;


	//SYSENTER/SYSCALL
	vmcb_save->Star = __readmsr(0xC0000081);//Contain selector of segments for syscalls
	vmcb_save->LStar = __readmsr(0xC0000082);//Addr of rip for the handler of syscall/KiSystemCall64 entry point of all syscalls
	vmcb_save->CStar = __readmsr(0xC0000083);//Same as LStar but for 32 bits
	vmcb_save->SfMask = __readmsr(0xC0000084);//Used to clear Rflags all bit set to 1 clear
	
	//Possible is not necessary cuz its used on intel but windows did it for compatibility
	vmcb_save->SysenterCs = __readmsr(0x174);
	vmcb_save->SysenterEsp = __readmsr(0x175);
	vmcb_save->SysenterEip = __readmsr(0x176);

	//Gs Hided in kernel useful for transition user kernel this contain thread in execution etc...
	vmcb_save->KernelGsBase = __readmsr(0xC0000102);

	//NPT need to be save if npt is enable
	vmcb_save->GPat = __readmsr(0x277);

	//Because we run in ring 0 CPL = Current Privilege Level so our is 0
	vmcb_save->Cpl = 0;



}
