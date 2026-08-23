#pragma once
#include "../../includes.h"
class vmcb
{
	public:
		void Vmcb(PVMCB ptr_vmcb, PCONTEXT context);
};

inline vmcb instance_vmcb;

