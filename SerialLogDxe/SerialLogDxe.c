#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/SerialIo.h>
#include <Library/MemoryAllocationLib.h>
#include <Guid/EventGroup.h>
#include <Library/DevicePathLib.h>
#include <Protocol/DevicePath.h>
#include <Library/HwInfoLib.h>
#include <Library/PrintLib.h>

STATIC EFI_EVENT mReadyToBootEvent;
STATIC EFI_SERIAL_IO_PROTOCOL *mSerialIo = NULL;

VOID
EFIAPI
LogPrint (
  IN CONST CHAR16 *Format,
  ...
)
{
  VA_LIST Marker;
  CHAR16  Wide[512];
  CHAR8   Ascii[1024];
  UINTN   AsciiLen = 0;
  UINTN   i;
  UINTN   Sent = 0;
  UINTN   Size;

  if (mSerialIo == NULL) {
    return;
  }

  VA_START(Marker, Format);
  UnicodeVSPrint(Wide, sizeof (Wide), Format, Marker);
  VA_END(Marker);

  UINTN WideLen = StrLen (Wide);

  for (i = 0; i < WideLen && AsciiLen < sizeof (Ascii) - 2; i++) {
    if (Wide[i] == L'\n') {
      Ascii[AsciiLen++] = '\r';
    }

    Ascii[AsciiLen++] = (CHAR8)Wide[i];
  }

  while (Sent < AsciiLen) {
    Size = AsciiLen - Sent;
    if (EFI_ERROR (mSerialIo->Write(mSerialIo, &Size, &Ascii[Sent]))) {
      break;
    }
    Sent += Size;
  }
}

STATIC EFI_SERIAL_IO_PROTOCOL *
EFIAPI
FindCom2 (
    VOID
)
{
    EFI_STATUS                  Status;
    EFI_HANDLE                  *Handles;
    EFI_DEVICE_PATH_PROTOCOL    *Node;
    UINTN                       HandleCount;
    UINTN                       Index;
    EFI_SERIAL_IO_PROTOCOL      *SerialIo = NULL;
    ACPI_HID_DEVICE_PATH        *Acpi;

    Status = gBS->LocateHandleBuffer (
        ByProtocol,
        &gEfiSerialIoProtocolGuid,
        NULL,
        &HandleCount,
        &Handles
    );

    if (EFI_ERROR (Status)) {
        Print (L"SerialLogDxe: no serial ports found\n");
        return NULL;
    }

    for (Index = 0; Index < HandleCount && SerialIo == NULL; Index++) {
        Node = DevicePathFromHandle (Handles[Index]);
        while (!IsDevicePathEnd (Node)) {
            if ((DevicePathType (Node) == ACPI_DEVICE_PATH) && (DevicePathSubType (Node) == ACPI_DP)) {
                Acpi = (ACPI_HID_DEVICE_PATH *)Node;
                if (Acpi->HID == EISA_PNP_ID (0x0501) && Acpi->UID == 1) {
                    Status = gBS->HandleProtocol (
                        Handles[Index],
                        &gEfiSerialIoProtocolGuid,
                        (VOID **)&SerialIo
                    );

                    if (EFI_ERROR (Status)) {
                        break;
                    }

                    break;
                }
            }
            Node = NextDevicePathNode (Node);
        }
    }

    FreePool (Handles);
    return SerialIo;
}

STATIC VOID
EFIAPI
ReadyToBootCallback (
    IN EFI_EVENT    Event,
    IN VOID         *Context
)
{
    gBS->CloseEvent (Event);

    mSerialIo = FindCom2();
    if (mSerialIo == NULL) {
        Print (L"SerialLogDxe: COM2 not found\n");
        return;
    }

    PrintSystemInfo ();
    PrintCpuInfo ();
    PrintMemoryInfo ();
    PrintPciDevices ();
    PrintStorageDevices ();

}

EFI_STATUS
EFIAPI
SerialLogDxeEntry (
    IN EFI_HANDLE ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
)
{
    return gBS->CreateEventEx (
        EVT_NOTIFY_SIGNAL,
        TPL_CALLBACK,
        ReadyToBootCallback,
        NULL,
        &gEfiEventReadyToBootGuid,
        &mReadyToBootEvent
    );
}
