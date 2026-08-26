#pragma once
#include "../../includes.h"
class handler
{
public:
	bool  HandleVmExit(PVMCB vmcb,UINT64 vmcb_pa);

};


inline handler instance_handler;

