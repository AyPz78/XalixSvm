#pragma once
#include "../includes.h"

namespace GlobalAllocation
{
	inline PVOID VmcbAddr[10];
	inline PVOID HostSaveArea[10];
	inline PVOID MsrPermissionMap[10];
}

class svm
{
public:

	bool SvmIsSupported();
	bool NptIsSupported();
	bool AllocateMemory();
;	void VirtualizeCpu();
	bool EnableSvm(unsigned long long hvstateaddr);

};

inline svm svm_instance;

