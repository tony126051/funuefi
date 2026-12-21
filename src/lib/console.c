/** @file
  Minimal console output (ConOut) with a tiny formatter.
**/

#include <stdarg.h>
#include <funuefi/console.h>
#include <funuefi/uefi.h>

STATIC
VOID
FunPutChar (
  IN CHAR16  Char
  )
{
  CHAR16  String[2];

  String[0] = Char;
  String[1] = 0;
  gST->ConOut->OutputString (gST->ConOut, String);
}

STATIC
VOID
FunPutString (
  IN CONST CHAR16  *String
  )
{
  gST->ConOut->OutputString (gST->ConOut, (CHAR16 *)String);
}

STATIC
VOID
FunPrintNumber (
  IN UINT64   Value,
  IN UINTN    Base,
  IN BOOLEAN  Upper
  )
{
  CHAR16        Buffer[32];
  UINTN         Position;
  CONST CHAR16  *Digits;

  Digits = Upper ? L"0123456789ABCDEF" : L"0123456789abcdef";

  Position = 32;
  Buffer[--Position] = 0;
  do {
    Buffer[--Position] = Digits[Value % Base];
    Value /= Base;
  } while (Value != 0);

  FunPutString (&Buffer[Position]);
}

VOID
FunConsoleClear (
  VOID
  )
{
  gST->ConOut->ClearScreen (gST->ConOut);
}

VOID
FunConsoleSetCursor (
  IN UINTN  Column,
  IN UINTN  Row
  )
{
  gST->ConOut->SetCursorPosition (gST->ConOut, Column, Row);
}

VOID
FunPrint (
  IN CONST CHAR16  *Format,
  ...
  )
{
  va_list  Marker;

  va_start (Marker, Format);
  while (*Format != 0) {
    if (*Format != L'%') {
      FunPutChar (*Format++);
      continue;
    }

    Format++;
    switch (*Format) {
      case 0:
        break;

      case L'%':
        FunPutChar (L'%');
        Format++;
        break;

      case L'c':
        FunPutChar ((CHAR16)va_arg (Marker, int));
        Format++;
        break;

      case L's':
      {
        CONST CHAR16  *String;

        String = va_arg (Marker, CONST CHAR16 *);
        FunPutString (String != NULL ? String : L"(null)");
        Format++;
        break;
      }

      case L'a':
      {
        CONST CHAR8  *String;
        CHAR16        Buffer[64];
        UINTN         Index;

        String = va_arg (Marker, CONST CHAR8 *);
        if (String == NULL) {
          String = "(null)";
        }
        while (*String != 0) {
          Index = 0;
          while ((*String != 0) && (Index < 63)) {
            Buffer[Index] = (CHAR16)*String;
            Index++;
            String++;
          }
          Buffer[Index] = 0;
          FunPutString (Buffer);
        }
        Format++;
        break;
      }

      case L'd':
      {
        INTN  Value;

        Value = va_arg (Marker, INTN);
        if (Value < 0) {
          FunPutChar (L'-');
          FunPrintNumber ((UINT64)(-(Value + 1)) + 1, 10, FALSE);
        } else {
          FunPrintNumber ((UINT64)Value, 10, FALSE);
        }
        Format++;
        break;
      }

      case L'u':
        FunPrintNumber ((UINT64)va_arg (Marker, UINTN), 10, FALSE);
        Format++;
        break;

      case L'x':
        FunPrintNumber ((UINT64)va_arg (Marker, UINTN), 16, FALSE);
        Format++;
        break;

      case L'X':
        FunPrintNumber ((UINT64)va_arg (Marker, UINTN), 16, TRUE);
        Format++;
        break;

      case L'p':
        FunPutString (L"0x");
        FunPrintNumber ((UINT64)(UINTN)va_arg (Marker, VOID *), 16, FALSE);
        Format++;
        break;

      default:
        FunPutChar (L'%');
        FunPutChar (*Format++);
        break;
    }
  }
  va_end (Marker);
}
