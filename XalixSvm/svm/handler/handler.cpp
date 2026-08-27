#include "handler.h"

extern "C"  bool  AsmHandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	return instance_handler.HandleVmExit(vmcb, vmcb_pa);
}

bool  handler::HandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	//If freeze that mean the rip is not at the good addr so possible you need to see if rip+= 2
	log("[VMEXIT] exitcode %p rip %p \n",vmcb->ControlArea.ExitCode,vmcb->StateSaveArea.Rip);

	auto exit_code = vmcb->ControlArea.ExitCode;//The code we intercept in our case CPUID 
	auto rip = vmcb->StateSaveArea.Rip;//rip need to be set after vmexit except for vmrun

	if (exit_code == VMEXIT_VMRUN)
	{
		vmcb->ControlArea.EventInj = 13 | 3 << 8 | 1 << 11 | 1 << 31;//inject #gp 
		// No need to advance rip the execption will do it
		return false;
	}
	if (exit_code == VMEXIT_CPUID)//0x72
	{
		log("[VmExit] Goat !!!!\n");
		auto magic = vmcb->StateSaveArea.Rax;//The info of cpuid so we can comm with that
		if (magic == 0x13371337)
		{
			vmcb->StateSaveArea.Rax = 0x13371337;
			log("[VmExit] Devirtualized successfully\n");
			return true;
		}

		int info[4];
		__cpuid(info, magic);
		vmcb->StateSaveArea.Rax = info[0];
		vmcb->StateSaveArea.Rip = vmcb->ControlArea.NRip;
		return false;
	}
	if (exit_code == VMEXIT_INVALID)
	{
		log("[VMEXIT] VMEXIT_INVALID\n");
		return true;
	}
	else
	{
		vmcb->StateSaveArea.Rip = vmcb->ControlArea.NRip;
	}

//	vmcb->StateSaveArea.Rip = rip + 2; //was removing freeze but no crash
//	log("[VmExit] Rip %p \n", vmcb->StateSaveArea.Rip);

	//__svm_vmrun(vmcb_pa);

	return false;
}