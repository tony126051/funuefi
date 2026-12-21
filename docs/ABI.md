# ABI 筆記

## x86_64

- UEFI 使用 Microsoft x64 ABI:RCX、RDX、R8、R9 傳前四個參數。
- 呼叫端必須保留 32 bytes shadow space。
- 進入函式時 `RSP % 16 == 8`;呼叫前需 `% 16 == 0`。
- 不可使用 red zone(中斷發生時會被覆蓋)→ `-mno-red-zone`。
- 可能需要 `__chkstk`(大型堆疊配置)→ 目前 `-mno-stack-arg-probe`,
  並避免 >4 KiB 的區域變數。
- `EFIAPI` 在 `x86_64-windows-gnu` target 下為空(Windows 預設就是 MS ABI)。

## AArch64

- AAPCS64:x0–x7 傳參數,x0 回傳值。
- SP 永遠保持 16-byte 對齊。
- x19–x28 為 callee-saved;x29 frame pointer、x30 link register。
- `EFIAPI` 為空。
- 用 `-mgeneral-regs-only` 避免編譯器使用 FP/SIMD 暫存器。

## PE/COFF

| 架構 | Machine | Subsystem | 輸出 |
|---|---|---|---|
| x86_64 | `0x8664` (`/machine:amd64`) | 10 = EFI Application | `BOOTX64.EFI` |
| AArch64 | `0xAA64` (`/machine:arm64`) | 10 = EFI Application | `BOOTAA64.EFI` |

映像需可重定位(firmware 會依載入位址套用 `.reloc`),因此連結時不要固定載入位址。
