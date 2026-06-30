#ifndef HW_INFO_LIB_H__
#define HW_INFO_LIB_H__

#include <Uefi.h>

VOID
EFIAPI
LogPrint (
    IN CONST CHAR16 *Format,
    ...);

VOID PrintSystemInfo (VOID);
VOID PrintCpuInfo    (VOID);
VOID PrintMemoryInfo (VOID);
VOID PrintPciDevices (VOID);
VOID PrintStorageDevices (VOID);

#endif
