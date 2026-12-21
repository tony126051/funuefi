#ifndef FUNUEFI_FILE_H
#define FUNUEFI_FILE_H

#include <Uefi.h>
#include <Protocol/SimpleFileSystem.h>

EFI_STATUS
FunOpenRoot (
  OUT EFI_FILE_PROTOCOL  **Root
  );

EFI_STATUS
FunOpenFile (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT EFI_FILE_PROTOCOL  **File
  );

EFI_STATUS
FunReadFile (
  IN EFI_FILE_PROTOCOL  *File,
  OUT VOID             **Buffer,
  OUT UINTN             *Size
  );

EFI_STATUS
FunListDirectory (
  IN EFI_FILE_PROTOCOL  *Dir
  );

#endif
