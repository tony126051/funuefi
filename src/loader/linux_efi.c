/** @file
  Linux kernel (EFI stub) loading.

  The kernel image is read from the ESP and loaded from memory with
  LoadImage(); the kernel command line is passed through the loaded
  image's LoadOptions before StartImage().
**/

#include <Uefi.h>
#include <Protocol/LoadedImage.h>
#include <funuefi/console.h>
#include <funuefi/file.h>
#include <funuefi/loader.h>
#include <funuefi/mem.h>
#include <funuefi/string.h>
#include <funuefi/uefi.h>

STATIC
EFI_STATUS
FunSetLoadOptions (
  IN EFI_HANDLE         ImageHandle,
  IN CONST CHAR16      *CommandLine,
  OUT VOID            **AllocatedOptions
  )
{
  EFI_STATUS                Status;
  EFI_LOADED_IMAGE_PROTOCOL *LoadedImage;
  CHAR16                   *Options;
  UINTN                     Length;

  *AllocatedOptions = NULL;

  if ((CommandLine == NULL) || (CommandLine[0] == 0)) {
    return EFI_SUCCESS;
  }

  LoadedImage = NULL;
  Status      = gBS->HandleProtocol (
                       ImageHandle,
                       &gEfiLoadedImageProtocolGuid,
                       (VOID **)&LoadedImage
                       );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Length = FunStrLen (CommandLine) + 1;

  //
  // LoadOptions is a NUL-terminated UCS-2 string on both architectures;
  // Linux reads it with ucs2_strnlen().
  //
  LoadedImage->LoadOptionsSize = Length * sizeof (CHAR16);
  Options = FunAllocatePool (LoadedImage->LoadOptionsSize);
  if (Options == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }
  FunStrCopy (Options, CommandLine, Length);

  LoadedImage->LoadOptions = Options;
  *AllocatedOptions        = Options;

  return EFI_SUCCESS;
}

EFI_STATUS
FunBootLinux (
  IN EFI_FILE_PROTOCOL          *Root,
  IN CONST FUNUEFI_CONFIG_ENTRY *Entry
  )
{
  EFI_STATUS         Status;
  EFI_FILE_PROTOCOL *File;
  VOID              *Kernel;
  UINTN              KernelSize;
  EFI_HANDLE         ImageHandle;
  UINTN              ExitDataSize;
  CHAR16            *ExitData;
  VOID              *LoadOptions;

  File = NULL;
  Status = FunOpenFile (Root, Entry->Path, &File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  open %s failed: %x\r\n", Entry->Path, (UINTN)Status);
    return Status;
  }

  Kernel     = NULL;
  KernelSize = 0;
  Status     = FunReadFile (File, &Kernel, &KernelSize);
  File->Close (File);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  read %s failed: %x\r\n", Entry->Path, (UINTN)Status);
    return Status;
  }

  FunPrint (L"Loading %s (%u bytes)\r\n", Entry->Path, KernelSize);

  ImageHandle = NULL;
  Status      = gBS->LoadImage (
                       FALSE,
                       gImageHandle,
                       NULL,
                       Kernel,
                       KernelSize,
                       &ImageHandle
                       );
  FunFreePool (Kernel);
  if (EFI_ERROR (Status)) {
    FunPrint (L"  LoadImage failed: %x\r\n", (UINTN)Status);
    return Status;
  }

  LoadOptions = NULL;
  Status = FunSetLoadOptions (ImageHandle, Entry->Options, &LoadOptions);
  if (EFI_ERROR (Status)) {
    gBS->UnloadImage (ImageHandle);
    return Status;
  }

  FunPrint (L"  LoadImage OK, starting kernel...\r\n");

  ExitDataSize = 0;
  ExitData     = NULL;
  Status       = gBS->StartImage (ImageHandle, &ExitDataSize, &ExitData);
  if (LoadOptions != NULL) {
    FunFreePool (LoadOptions);
  }

  FunPrint (L"  kernel returned: %x\r\n", (UINTN)Status);
  if (ExitData != NULL) {
    FunPrint (L"  exit data: %s\r\n", ExitData);
    gBS->FreePool (ExitData);
  }
  if (EFI_ERROR (Status)) {
    gBS->UnloadImage (ImageHandle);
  }

  return Status;
}
