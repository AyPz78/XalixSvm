#pragma once
#include "../includes.h"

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

