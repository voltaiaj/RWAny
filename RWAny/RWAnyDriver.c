#include <ntifs.h>
#include "RWAnyCommon.h"

#define DRIVER_PREFIX "RWAny: "
#define DRIVER_TAG 'RWAn'

VOID DriverUnload(PDRIVER_OBJECT);
NTSTATUS RWAnyCreateClose(PDEVICE_OBJECT, PIRP);
NTSTATUS OnDeviceControl(PDEVICE_OBJECT, PIRP);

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
		return status;
	}

	DriverObject->DriverUnload = DriverUnload;
	DriverObject->MajorFunction[IRP_MJ_CREATE] = RWAnyCreateClose;
	DriverObject->MajorFunction[IRP_MJ_CLOSE] = RWAnyCreateClose;
	DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = OnDeviceControl;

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

NTSTATUS OnDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);
	PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
	NTSTATUS status = STATUS_SUCCESS;
	switch (stack->Parameters.DeviceIoControl.IoControlCode) {
	case IOCTL_RW_ANY_READ:
	case IOCTL_RW_ANY_WRITE:
		if (stack->Parameters.DeviceIoControl.InputBufferLength < sizeof(ReadWriteData) || stack->Parameters.DeviceIoControl.OutputBufferLength == 0) {
			status = STATUS_BUFFER_TOO_SMALL;
			break;
		}
		if ((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer == NULL) {
			status = STATUS_INVALID_PARAMETER;
			break;
		}
		NT_ASSERT(Irp->MdlAddress);
		PVOID buffer = MmGetSystemAddressForMdlSafe(Irp->MdlAddress, NormalPagePriority);
		if (buffer == NULL) {
			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		PEPROCESS targetProcess;
		status = PsLookupProcessByProcessId(UlongToHandle(((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer)->ProcessId), &targetProcess);
		if (!NT_SUCCESS(status)) {
			break;
		}

		KAPC_STATE apcState;
		KeStackAttachProcess(targetProcess, &apcState);
		__try {
			__try {
				if (stack->Parameters.DeviceIoControl.IoControlCode == IOCTL_RW_ANY_READ) {
					RtlCopyMemory(buffer, (PVOID)((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer)->Address, ((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer)->Size);
					Irp->IoStatus.Information = ((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer)->Size;
				}
				else if (stack->Parameters.DeviceIoControl.IoControlCode == IOCTL_RW_ANY_WRITE) {
					RtlCopyMemory((PVOID)((ReadWriteData*)Irp->AssociatedIrp.SystemBuffer)->Address, buffer, stack->Parameters.DeviceIoControl.InputBufferLength);
					Irp->IoStatus.Information = stack->Parameters.DeviceIoControl.InputBufferLength;
				}
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				status = GetExceptionCode();
			}
		}
		__finally {
			KeUnstackDetachProcess(&apcState);
		}
		break;
	default:
		status = STATUS_INVALID_DEVICE_REQUEST;
		break;
	}
	Irp->IoStatus.Status = status;
	IoCompleteRequest(Irp, IO_NO_INCREMENT);
	return status;
}