#pragma once
#include <ntddk.h>
#include <cstdint>
#include <immintrin.h>
#include <intrin.h>

#define log(...) DbgPrintEx(0, 0, __VA_ARGS__)

#include "Defines/SVM_ControlArea.h"
#include "Defines/SVM_NestedPaging.h"
#include "Defines/SVM_Platform.h"
#include "Defines/SVM_ProcessorData.h"
#include "Defines/SVM_Descriptor.h"

namespace GlobalAllocation
{
	inline PVOID VmcbAddr[10];
	inline PVOID HostSaveArea[10];
}

using namespace SVM;

#include "svm/vmcb/vmcb.h"
#include "svm/svm.h"