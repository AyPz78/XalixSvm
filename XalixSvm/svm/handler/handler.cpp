#include "handler.h"

extern "C"  bool  AsmHandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	return instance_handler.HandleVmExit(vmcb, vmcb_pa);
}

bool  handler::HandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	log("[VMEXIT] exitcode %p rip %p \n",vmcb->ControlArea.ExitCode,vmcb->StateSaveArea.Rip);
	static ULONG count = 0;
	count++;
	if (count > 10000) return true; // dévirtualiser
	auto exit_code = vmcb->ControlArea.ExitCode;//The code we intercept in our case CPUID 
	auto rip = vmcb->StateSaveArea.Rip;//rip need to be set after vmexit except for vmrun
	if (exit_code == VMEXIT_VMRUN)
	{
		vmcb->ControlArea.EventInj = 13 | 3 << 8 | 1 << 11 | 1 << 31;//inject #gp 
		// No need to advance rip the execption will do it
	}
	if (exit_code == VMEXIT_CPUID)//0x72
	{
		auto magic = vmcb->StateSaveArea.Rax;//The info of cpuid so we can comm with that
		if (magic == 0x13371337)
		{
			log("[VmExit] Devirtualized successfully\n");
			return true;
		}
	/*	int info[4];
		__cpuid(info, magic);*/

	}

	vmcb->StateSaveArea.Rip = rip + 2;

	//__svm_vmrun(vmcb_pa);

	return false;
}