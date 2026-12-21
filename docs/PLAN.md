# funuefi 專案規劃

## 定位

- UEFI 應用程式 / Bootloader,跑在既有 UEFI 韌體之上。
- 語言:C17 + EDK2 MdePkg headers。
- 開發驗證:QEMU x86_64(OVMF)、QEMU aarch64(`virt` + AAVMF)。
- 輸出以文字模式優先。
- 載入目標:先 Linux kernel(EFI stub),之後自製 OS(自有 ELF loader)。

## 里程碑

| 里程碑 | 內容 | 驗收 |
|---|---|---|
| M1 | 雙架構 hello world | QEMU serial 出現 `funuefi: Hello from <arch> UEFI!` |
| M2 | 建置與 CI 完善 | `make test` 在 CI 雙架構通過 |
| M3 | UEFI 服務層 | 記憶體、SimpleFileSystem、GOP、事件 |
| M4 | Loader | 選單、Linux EFI stub、自製 OS ELF boot backend |
| M5 | 選配 | Secure Boot 簽章、圖形選單、網路開機 |

## 技術決策

- PE32+ COFF,Subsystem 10(EFI Application),Machine `0x8664` / `0xAA64`。
- clang cross target:`x86_64-unknown-windows-gnu`、`aarch64-unknown-windows-gnu`;
  連結用 `lld-link`。
- 不走 EDK2 BaseTools,自製 Makefile + MdePkg headers;需要時再升級為 EDK2 package。
- ESP 以 QEMU vvfat 目錄(`fat:rw:qemu/esp`)掛載;CI 用同一套。
- Linux kernel 透過 `LoadImage` + `StartImage`(EFI stub);自製 OS 走
  memory map → `ExitBootServices` → 跳 ELF entry。

## Loader 架構(M4 預定)

```
loader/
  menu.c        # 選單(共用)
  backend.h     # loader_backend { probe, load }
  linux_efi.c   # LoadImage/StartImage(EFI stub)
  elf_boot.c    # 自製 OS:ExitBootServices → 跳 ELF entry
```

## M1 工作項目

- [x] Repo 結構
- [x] x86_64 / aarch64 entry 組語
- [x] `efi_main` hello world
- [x] Makefile(cross compile + lld-link)
- [x] QEMU run scripts
- [x] CI 煙霧測試
- [x] x86_64 QEMU 驗證(OVMF)
- [ ] aarch64 QEMU 驗證(AVMF;CI 執行)
