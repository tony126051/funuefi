# funuefi

跨架構(x86_64 / AArch64)的 UEFI 開機載入器。

目前進度:**M1** — 在 QEMU + OVMF/AAVMF 上載入並輸出 hello 訊息。

## 需求

- clang / lld(`lld-link`)
- make、git
- QEMU:`qemu-system-x86_64`(x86 測試)、`qemu-system-aarch64`(ARM 測試)
- 韌體:OVMF(x86)、AAVMF / QEMU_EFI(ARM)
- EDK2 MdePkg headers(`make headers` 會自動取得)

Debian/Ubuntu 範例:

```sh
sudo apt install clang lld make git qemu-system-x86 qemu-system-arm \
                 ovmf qemu-efi-aarch64 mtools
```

## 建置

```sh
make headers   # 第一次:取得 EDK2 MdePkg headers
make           # 產出 build/BOOTX64.EFI 與 build/BOOTAA64.EFI
```

## 執行 / 測試

```sh
make test-x86_64   # QEMU + OVMF,檢查 serial 輸出
make test-aarch64  # QEMU + AAVMF,檢查 serial 輸出
make test          # 兩者都跑
```

或手動:

```sh
make esp
./qemu/run-x86_64.sh
./qemu/run-aarch64.sh
```

## 目錄結構

```
src/
  main.c               共用進入點 efi_main
  arch/x86_64/entry.S  MS x64 ABI 入口
  arch/aarch64/entry.S AAPCS64 入口
  lib/mem.c             freestanding memcpy/memset/memmove/memcmp
qemu/                   QEMU 啟動腳本與 ESP 目錄
ci/                     自動化煙霧測試
docs/                   規劃與技術筆記
.github/workflows/      CI
```

## Roadmap

- **M1**:雙架構 hello world + QEMU 測試(done/進行中)
- **M2**:建置與 CI 完善
- **M3**:UEFI 服務層(記憶體、檔案系統、GOP、事件)
- **M4**:Loader(選單、Linux EFI stub、自製 OS ELF 載入 + ExitBootServices)
- **M5**(選配):Secure Boot 簽章、圖形選單、網路開機
