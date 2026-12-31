// RWAnyClient.cpp : This file contains the 'main' function. Program execution begins and ends there.
#include <Windows.h>
#include <winioctl.h>
#include <stdio.h>
#include "..\RWAny\RWAnyCommon.h"

void DisplayData(ULONGLONG address, BYTE const* data, DWORD size) {
	for (DWORD i = 0; i < size; ++i) {
		if (i % 16 == 0) {
			printf("%016llX: ", address + i);
		}
		printf("%02X ", data[i]);
		if (i % 16 == 15) {
			printf("\n");
		}
	}
	//printf("\n");
}

int main(int argc, char* argv[])
{
	if (argc < 5) {
		printf("Usage: RWAnyClient.exe <Read/Write> <ProcessId> <Address> <Size|Data>\n");
		return 1;

	}

	ReadWriteData data;
	data.ProcessId = strtoul(argv[2], NULL, 0);
	data.Address = strtoull(argv[3], NULL, 0);
	CHAR mode = toupper(argv[1][0]);

	BYTE buffer[1 << 16];
	DWORD bytesReturned;

	switch (mode) {
	case 'R':
		data.Size = strtoul(argv[4], NULL, 0);
		if (data.Size > sizeof(buffer)) {
			printf("Size too large. Max size is %zu bytes.\n", sizeof(buffer));
			return 1;
		}
		HANDLE hDevice = CreateFileW(L"\\\\.\\RWAny", GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hDevice == INVALID_HANDLE_VALUE) {
			wprintf(L"Failed to open device. Error: %lu\n", GetLastError());
			return 1;
		}

		if (DeviceIoControl(hDevice, IOCTL_RW_ANY_READ, &data, sizeof(ReadWriteData), buffer, data.Size, &bytesReturned, NULL)) {
			if (bytesReturned == 0) {
				printf("No data read. Error: %lu\n", GetLastError());
				CloseHandle(hDevice);
				return 1;
			}

			DisplayData(data.Address, buffer, bytesReturned);
			CloseHandle(hDevice);
			break;
		}
		else {
			printf("Failed to read data. Error: %lu\n", GetLastError());
			CloseHandle(hDevice);
			return 1;
		}
		
	case 'W':
		// Handle write operation
		for (int i = 0; i < argc - 4; ++i) {
			buffer[i] = (BYTE)strtoul(argv[4 + i], NULL, 0);
		}
		HANDLE hDeviceWrite = CreateFileW(L"\\\\.\\RWAny", GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hDeviceWrite == INVALID_HANDLE_VALUE) {
			wprintf(L"Failed to open device for writing. Error: %lu\n", GetLastError());
			return 1;
		}
		if (!DeviceIoControl(hDeviceWrite, IOCTL_RW_ANY_WRITE, &data, sizeof(ReadWriteData), buffer, argc - 4, &bytesReturned, NULL)) {
			printf("Failed to write data. Error: %lu\n", GetLastError());
			CloseHandle(hDeviceWrite);
			return 1;
		}
		CloseHandle(hDeviceWrite);
		break;
	}
	
	return 0;
}