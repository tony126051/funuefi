/** @file
  SimpleFileSystem helpers: open the ESP root, read files, list directories.
**/

#include <Uefi.h>
#include <Guid/FileInfo.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <funuefi/console.h>
#include <funuefi/file.h>
#include <funuefi/mem.h>
#include <funuefi/uefi.h>

STATIC EFI_GUID  mLoadedImageProtocolGuid = {
  0x5B1B31A1, 0x9562, 0x11D2, { 0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};

STATIC EFI_GUID  mSimpleFileSystemProtocolGuid = {
  0x964E5B22, 0x6459, 0x11D2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};

STATIC EFI_GUID  mFileInfoGuid = {
  0x09576E92, 0x6D3F, 0x11D2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B }
};

EFI_STATUS
FunOpenRoot (
  OUT EFI_FILE_PROTOCOL  **Root
  )
{
  EFI_STATUS                       Status;
  EFI_LOADED_IMAGE_PROTOCOL        *LoadedImage;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *FileSystem;

  if (Root == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  *Root = NULL;

  LoadedImage = NULL;
  Status      = gBS->HandleProtocol (
                       gImageHandle,
                       &mLoadedImageProtocolGuid,
                       (VOID **)&LoadedImage
                       );
  if (EFI_ERROR (Status)) {
    return Status;
  }
  if (LoadedImage->DeviceHandle == NULL) {
    return EFI_NOT_FOUND;
  }

  FileSystem = NULL;
  Status     = gBS->HandleProtocol (
                      LoadedImage->DeviceHandle,
                      &mSimpleFileSystemProtocolGuid,
                      (VOID **)&FileSystem
                      );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return FileSystem->OpenVolume (FileSystem, Root);
}

EFI_STATUS
FunOpenFile (
  IN EFI_FILE_PROTOCOL  *Root,
  IN CONST CHAR16       *Path,
  OUT EFI_FILE_PROTOCOL  **File
  )
{
  if ((Root == NULL) || (Path == NULL) || (File == NULL)) {
    return EFI_INVALID_PARAMETER;
  }
  *File = NULL;

  return Root->Open (Root, File, (CHAR16 *)Path, EFI_FILE_MODE_READ, 0);
}

EFI_STATUS
FunReadFile (
  IN EFI_FILE_PROTOCOL  *File,
  OUT VOID             **Buffer,
  OUT UINTN             *Size
  )
{
  EFI_STATUS     Status;
  EFI_FILE_INFO *Info;
  UINTN          InfoSize;
  UINTN          Total;
  UINT8         *Data;

  if ((File == NULL) || (Buffer == NULL) || (Size == NULL)) {
    return EFI_INVALID_PARAMETER;
  }
  *Buffer = NULL;
  *Size   = 0;

  Info     = NULL;
  InfoSize = 0;
  Status   = File->GetInfo (File, &mFileInfoGuid, &InfoSize, NULL);
  if (EFI_ERROR (Status) && (Status != EFI_BUFFER_TOO_SMALL)) {
    return Status;
  }
  if (InfoSize == 0) {
    return EFI_DEVICE_ERROR;
  }

  Info = FunAllocatePool (InfoSize);
  if (Info == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = File->GetInfo (File, &mFileInfoGuid, &InfoSize, Info);
  if (EFI_ERROR (Status)) {
    FunFreePool (Info);
    return Status;
  }

  Data = FunAllocatePool ((UINTN)Info->FileSize + 1);
  if (Data == NULL) {
    FunFreePool (Info);
    return EFI_OUT_OF_RESOURCES;
  }

  Total = 0;
  while (Total < (UINTN)Info->FileSize) {
    UINTN  Chunk;

    Chunk  = (UINTN)Info->FileSize - Total;
    Status = File->Read (File, &Chunk, Data + Total);
    if (EFI_ERROR (Status)) {
      break;
    }
    if (Chunk == 0) {
      break;
    }
    Total += Chunk;
  }
  FunFreePool (Info);

  if (EFI_ERROR (Status)) {
    FunFreePool (Data);
    return Status;
  }

  Data[Total] = 0;
  *Buffer     = Data;
  *Size       = Total;

  return EFI_SUCCESS;
}

EFI_STATUS
FunListDirectory (
  IN EFI_FILE_PROTOCOL  *Dir
  )
{
  EFI_STATUS     Status;
  EFI_STATUS     ReadStatus;
  UINT64         Buffer[128];
  UINTN          BufferSize;
  EFI_FILE_INFO *Info;

  if (Dir == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EFI_SUCCESS;
  for (;;) {
    BufferSize = sizeof (Buffer);
    ReadStatus = Dir->Read (Dir, &BufferSize, Buffer);
    if ((ReadStatus == EFI_SUCCESS) && (BufferSize == 0)) {
      break;
    }
    if (EFI_ERROR (ReadStatus)) {
      Status = ReadStatus;
      break;
    }

    Info = (EFI_FILE_INFO *)Buffer;
    if ((Info->FileName[0] == L'.') &&
        ((Info->FileName[1] == 0) ||
         ((Info->FileName[1] == L'.') && (Info->FileName[2] == 0)))) {
      continue;
    }

    FunPrint (
      L"  %s%s (%u bytes)\r\n",
      Info->FileName,
      ((Info->Attribute & EFI_FILE_DIRECTORY) != 0) ? L" [dir]" : L"",
      (UINTN)Info->FileSize
      );
  }

  return Status;
}
