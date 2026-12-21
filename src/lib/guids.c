/** @file
  Protocol GUID definitions normally provided by EDK2 libraries.

  The MdePkg headers only declare these as extern, so a freestanding
  image that does not link against EDK2 libraries has to define them.
**/

#include <Uefi.h>
#include <Guid/FileInfo.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>

EFI_GUID  gEfiLoadedImageProtocolGuid = {
  0x5B1B31A1, 0x9562, 0x11D2, { 0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};

EFI_GUID  gEfiSimpleFileSystemProtocolGuid = {
  0x964E5B22, 0x6459, 0x11D2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};

EFI_GUID  gEfiFileInfoGuid = {
  0x09576E92, 0x6D3F, 0x11D2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};
