#include "svm.h"
extern "C" NTSYSAPI VOID RtlCaptureContext(
	PCONTEXT ContextRecord
);



bool svm::SvmIsSupported()
{

	//support AMD-V/SVM
	int cpuInfo[4] = {};
	__cpuid(cpuInfo, CPUID_SVM_FEATURES_EX);
	log("[SVM-SUPPORTED] CpuInfo %x \n", cpuInfo[2] & 1 << 2);
	if ((cpuInfo[2] & 1 << 2) == 0)
	{
		log("[SVM-ERROR] CPUID_SVM_FEATURES_EX = 0 \n");
		return false;
	}

	//SVM not disabled by BIOS(VM_CR.SVMDIS)
	auto msr = __readmsr(SVM_MSR_VM_CR);
	log("[SVM-SUPPORTED]  SVM_MSR_VM_CR %llx \n", msr & SVM_VM_CR_SVMDIS);
	if ((msr & SVM_VM_CR_SVMDIS) != 0)
	{
		log("[SVM-ERROR]  SVM_MSR_VM_CR != 0 \n");
		return false;
	}

	return true;
}


bool svm::NptIsSupported()
{

	//Nested Paging supported
	int cpuInfo[4] = {};
	__cpuid(cpuInfo, CPUID_SVM_FEATURES);
	log("[NPT-SUPPORTED]  CpuInfo %x \n", cpuInfo[3] & 1 << 0);
	if ((cpuInfo[3] & 1 << 0) == 0)
	{
		log("[NPT-ERROR] Nested Paging not supported = 0 \n");
		return false;
	}


	return true;
}

bool svm::AllocateMemory()
{

	return true;
}


bool svm::EnableSvm(unsigned long long hvstateaddr)
{
	auto msr = __readmsr(IA32_MSR_EFER);
	log("[ENABLE-SVM]  EFER_SVME %llx \n", msr & EFER_SVME);
	__writemsr(IA32_MSR_EFER, msr | EFER_SVME);

	//
	__writemsr(SVM_MSR_VM_HSAVE_PA, hvstateaddr);

	return true;
}

void svm::VirtualizeCpu()
{
	PROCESSOR_NUMBER ProcNumber;//structure info cpu Group and Number
	GROUP_AFFINITY old_affinity = {};//We need to give the info of cpu Group,Number to force the thread exercution in another cpu
	PHYSICAL_ADDRESS maxPhys;
	maxPhys.QuadPart = MAXULONG64;
	//Get the number of cpu 
	ULONG Count = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
	log("[CPU] Count %d\n", Count);
	for (ULONG i = 0; i < Count; i++)
	{
		//init struct ProcNumer for each cpu 
		KeGetProcessorNumberFromIndex(i, &ProcNumber);
		log("[CPU] Group %d Number %d\n", ProcNumber.Group,ProcNumber.Number);

		//init GROUP_AFFINITY
		GROUP_AFFINITY current_affinity = {};
		current_affinity.Mask = 1ULL << ProcNumber.Number;//Mask take this
		current_affinity.Group = ProcNumber.Group;//Group take the group

		//Force the thread to run in the cpu we selected
		KeSetSystemGroupAffinityThread(&current_affinity, &old_affinity);


		//Allocate ContigousMemory NonPaged physical mem
		GlobalAllocation::VmcbAddr[i] = MmAllocateContiguousMemory(PAGE_SIZE_4KB, maxPhys);
		log("[ALLOC]  Vmcb Addr %p \n", GlobalAllocation::VmcbAddr[i]);

		GlobalAllocation::HostSaveArea[i] = MmAllocateContiguousMemory(PAGE_SIZE_4KB, maxPhys);
		log("[ALLOC]  HostSaveArea Addr %p \n", GlobalAllocation::HostSaveArea[i]);

		if (GlobalAllocation::HostSaveArea[i] == NULL || GlobalAllocation::VmcbAddr[i] == NULL)
		{
			KeRevertToUserGroupAffinityThread(&old_affinity);
			continue;
		}

		//Set to zero all bytes to avoid issue for random bytes
		RtlZeroMemory(GlobalAllocation::VmcbAddr[i], PAGE_SIZE_4KB);
		RtlZeroMemory(GlobalAllocation::HostSaveArea[i], PAGE_SIZE_4KB);
		
		//the return addr of the allocation is a virtual address and we need to give a physical addr to the MSR VM_HSAVE_PA (0xC0010117)
		PHYSICAL_ADDRESS PhyHvStateAddr = MmGetPhysicalAddress(GlobalAllocation::HostSaveArea[i]);

		//Active Virtualization For each cpu before RtlCaptureContext
		EnableSvm(PhyHvStateAddr.QuadPart);


		//Get Context for the VMCB
		CONTEXT context;
		RtlCaptureContext(&context);
		log("[CONTEXT] context %p \n", context.Rcx);//Test rcx of the current thread...

	

	

	

		instance_vmcb.Vmcb((PVMCB)GlobalAllocation::VmcbAddr[i],&context);

	

		//Return to the original cpu
		KeRevertToUserGroupAffinityThread(&old_affinity);
	}
}