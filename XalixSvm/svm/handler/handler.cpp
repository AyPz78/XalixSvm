#include "handler.h"

extern "C"  bool  AsmHandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	return instance_handler.HandleVmExit(vmcb, vmcb_pa);
}

bool  handler::HandleVmExit(PVMCB vmcb, UINT64 vmcb_pa)
{
	auto exit_code = vmcb->ControlArea.ExitCode;//The code we intercept in our case CPUID 
	auto rip = vmcb->StateSaveArea.Rip;//Can be useful
	if (exit_code == VMEXIT_VMRUN)
	{
		vmcb->ControlArea.EventInj = 13 | 3 << 8 | 1 << 11 | 1 << 31;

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
		
		vmcb->StateSaveArea.Rip = vmcb->ControlArea.NRip;//Nrip = rip + 2 cpu will do the job for the size
	}

	return false;
}