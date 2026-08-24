#include "vmcb.h"

extern "C" void getsgdt(KDESCRIPTOR* descriptor);
extern "C" void getsidt(KDESCRIPTOR* descriptor);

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


void vmcb::Vmcb(PVMCB ptr_vmcb, PCONTEXT context)
{
	PVMCB_CONTROL_AREA vmcb_control = &ptr_vmcb->ControlArea;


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
	vmcb_save->IdtrBase = (UINT64)gdtr.Base;
	vmcb_save->IdtrLimit = idtr.Limit;

	//Segments
	auto SegCs = GetSegDescriptor(context->SegCs,(UINT64)gdtr.Base);
	vmcb_save->CsSelector = context->SegCs;
	//vmcb_save->CsBase = SegCs->Fields.BaseHigh << 16 | SegCs->Fields.BaseLow >> 12
	auto SegDs = GetSegDescriptor(context->SegEs,(UINT64)gdtr.Base);
	vmcb_save->DsSelector = context->SegDs;
	auto SegFs = GetSegDescriptor(context->SegFs,(UINT64)gdtr.Base);
	vmcb_save->FsSelector = context->SegFs;
	auto SegGs = GetSegDescriptor(context->SegGs,(UINT64)gdtr.Base);
	vmcb_save->GsSelector = context->SegGs;
	auto SegSs = GetSegDescriptor(context->SegSs,(UINT64)gdtr.Base);
	vmcb_save->SsSelector = context->SegSs;



	//control register
	vmcb_save->Cr0 = __readcr0();
	vmcb_save->Cr2 = __readcr2();
	vmcb_save->Cr3 = __readcr3();
	vmcb_save->Cr4 = __readcr4();

	//register
	vmcb_save->Rax = context->Rax;//a revoir
	vmcb_save->Rsp = context->Rsp;
	vmcb_save->Rip = context->Rip;

	//Debug Register
	vmcb_save->Dr6 = context->Dr6;
	vmcb_save->Dr7 = context->Dr7;

}
