// RWAnyClient.cpp : This file contains the 'main' function. Program execution begins and ends there.
#include <Windows.h>
#include <winioctl.h>
#include <stdio.h>
#include "..\RWAny\RWAnyCommon.h"

int main(int argc, char* argv[])
{
	HANDLE hDevice = CreateFileW(L"\\\\.\\RWAny", GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hDevice == INVALID_HANDLE_VALUE) {
		wprintf(L"Failed to open device. Error: %lu\n", GetLastError());
		return 1;
	}

	DeviceIoControl(hDevice, IOCTL_RW_ANY_SET, NULL, 0, NULL, 0, NULL, NULL);
	return 0;
}