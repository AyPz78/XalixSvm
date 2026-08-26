#pragma once
#include <ntddk.h>
#include <cstdint>
#include <immintrin.h>
#include <intrin.h>

#include "Defines/SVM_ControlArea.h"
#include "Defines/SVM_NestedPaging.h"
#include "Defines/SVM_Platform.h"
#include "Defines/SVM_ProcessorData.h"
#include "Defines/SVM_Descriptor.h"

#define log(...) DbgPrintEx(0, 0, __VA_ARGS__)
using namespace SVM;

#include "svm/vmcb/vmcb.h"
#include "svm/svm.h"
#include "svm/handler/handler.h"