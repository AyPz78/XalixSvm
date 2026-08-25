#pragma once
#include "../../includes.h"
class vmcb
{
	public:
		void Vmcb(PVMCB ptr_vmcb, PCONTEXT context, ULONG cpu_index);
};

inline vmcb instance_vmcb;

