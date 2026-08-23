#include "../includes.h"




void DrvUnload(PDRIVER_OBJECT drv_object)
{
	log("[Xalix] Drv UnLoaded");
}


NTSTATUS DriverEntry(PDRIVER_OBJECT drv_object, PUNICODE_STRING reg_path)
{
	UNREFERENCED_PARAMETER(reg_path);
	log("[Xalix] 0- Drv Loaded \n");
	drv_object->DriverUnload = DrvUnload;

	
	log("[Xalix] 1- Checking Support \n");

	if (!svm_instance.SvmIsSupported() || !svm_instance.NptIsSupported())
		return STATUS_UNSUCCESSFUL;

	log("[Xalix] Svm and Npt are Supported \n");

	log("[Xalix] 4- Starting Virtualization of Cpu \n");

	svm_instance.VirtualizeCpu();
	


	return STATUS_SUCCESS;
}