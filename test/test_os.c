/** @file
  Bare-metal test OS payload for the funuefi ELF backend.

  It runs after ExitBootServices(), so it writes directly to the serial
  console instead of using UEFI services.
**/

#include <stdint.h>
#include <funuefi/bootinfo.h>

#if defined (__x86_64__)
static void
PutChar (
  char  Ch
  )
{
  __asm__ volatile ("outb %0, %1" : : "a" ((uint8_t)Ch), "Nd" ((uint16_t)0x3F8));
}
#else
static void
PutChar (
  char  Ch
  )
{
  *(volatile uint32_t *)0x09000000UL = (uint32_t)(uint8_t)Ch;
}
#endif

static void
PutString (
  const char  *String
  )
{
  while (*String != 0) {
    PutChar (*String++);
  }
}

static void
PutHex (
  uint64_t  Value
  )
{
  static const char  Digits[] = "0123456789abcdef";
  int                Index;

  for (Index = 60; Index >= 0; Index -= 4) {
    PutChar (Digits[(Value >> Index) & 0xF]);
  }
}

void
test_os_main (
  FUNUEFI_BOOT_INFO  *BootInfo
  )
{
  PutString ("funuefi: test OS running after ExitBootServices\r\n");

  if ((BootInfo == 0) || (BootInfo->Magic != FUNUEFI_BOOT_INFO_MAGIC)) {
    PutString ("funuefi: test OS boot info INVALID\r\n");
  } else {
    PutString ("funuefi: test OS boot info OK, mmap size=0x");
    PutHex (BootInfo->MemoryMapSize);
    PutString (" rsdp=0x");
    PutHex (BootInfo->AcpiRsdp);
    PutString ("\r\n");
  }

  for (;;) {
#if defined (__x86_64__)
    __asm__ volatile ("cli; hlt");
#else
    __asm__ volatile ("wfi");
#endif
  }
}
