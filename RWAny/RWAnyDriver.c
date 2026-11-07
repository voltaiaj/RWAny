#include <ntifs.h>
#include "RWAnyCommon.h"

#define DRIVER_PREFIX "RWAny: "
#define DRIVER_TAG 'RWAn'

VOID DriverUnload(PDRIVER_OBJECT);
NTSTATUS RWAnyCreateClose(PDEVICE_OBJECT, PIRP);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(RegistryPath);

	NTSTATUS status = STATUS_SUCCESS;
	PDEVICE_OBJECT DeviceObject = NULL;
	BOOLEAN symbolicLinkCreated = FALSE;

	do {
		UNICODE_STRING deviceName = RTL_CONSTANT_STRING(L"\\Device\\RWAny");
		status = IoCreateDevice(
			DriverObject,
			0,
			&deviceName,
			FILE_DEVICE_UNKNOWN,
			FILE_DEVICE_SECURE_OPEN,
			FALSE,
			&DeviceObject
		);
		if (!NT_SUCCESS(status)) {
			KdPrint((DRIVER_PREFIX "Failed to create device (0x%08X)\n", status));
			break;
		}
		UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\DosDevices\\RWAny");
		status = IoCreateSymbolicLink(&symbolicLinkName, &deviceName);
		if (!NT_SUCCESS(status)) {
			KdPrint((DRIVER_PREFIX "Failed to create symbolic link (0x%08X)\n", status));
			break;
		}
		symbolicLinkCreated = TRUE;
	} while (FALSE);

	if (!NT_SUCCESS(status)) {
		if (symbolicLinkCreated) {
			UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\DosDevices\\RWAny");
			IoDeleteSymbolicLink(&symbolicLinkName);
		}
		if (DeviceObject) {
			IoDeleteDevice(DeviceObject);
		}
	}

	DriverObject->DriverUnload = DriverUnload;
	DriverObject->MajorFunction[IRP_MJ_CREATE] = RWAnyCreateClose;
	DriverObject->MajorFunction[IRP_MJ_CLOSE] = RWAnyCreateClose;
	// Additional driver initialization code can go here
	return status;
}

VOID DriverUnload(PDRIVER_OBJECT DriverObject)
{
	UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\??\\RWAny");
	IoDeleteSymbolicLink(&symbolicLinkName);
	IoDeleteDevice(DriverObject->DeviceObject);
}

NTSTATUS RWAnyCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);
	Irp->IoStatus.Status = STATUS_SUCCESS;
	Irp->IoStatus.Information = 0;
	IoCompleteRequest(Irp, IO_NO_INCREMENT);
	return STATUS_SUCCESS;
}