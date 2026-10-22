#ifndef GUIDS_H
#define GUIDS_H
#include "efiapi/Base.h"
#include "efiapi/Protocols.h"

extern EFI_GUID gEfiLoadedImageProtocolGuid;
extern EFI_GUID gEfiSimpleFileSystemProtocolGuid;
extern EFI_GUID gEfiGraphicsOutputProtocolGuid;
extern EFI_GUID gEfiDevicePathProtocolGuid;
extern EFI_GUID gEfiFileInfoGuid;
extern EFI_GUID gEfiACPITableGuid;
extern EFI_GUID gEfiACPI20TableGuid;


EFI_DEVICE_PATH_PROTOCOL *DevicePathFromHandle(EFI_BOOT_SERVICES *bs, EFI_HANDLE handle);

int CompareGuid(const EFI_GUID *guid1, const EFI_GUID *guid2, EFI_BOOT_SERVICES *bs);

#endif // GUIDS_H