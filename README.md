# funuefi

[![CI](https://github.com/tony126051/funuefi/actions/workflows/ci.yml/badge.svg)](https://github.com/tony126051/funuefi/actions/workflows/ci.yml)

跨架構(x86_64 / AArch64)的 UEFI 開機載入器。

目前進度:**M4 完成** — 選單、Linux EFI stub(真實 kernel 已驗證)、ELF64 + `ExitBootServices`、high-half `load_offset`;AArch64 已成功開機 ArceOS。

相關文件:[spec.md](./spec.md) · [roadmap.md](./roadmap.md) · [docs/ABI.md](./docs/ABI.md)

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
make ai-demo       # funuefi -> AeroTensor-G1 ArceOS -> NPU GEMM(AArch64)
```

`make ai-demo` 需要 AeroTensor-G1 的 ArceOS checkout,預設 `../aerotensorg1/arceos`,可用 `AEROTENSOR_ARCEOS=/path/to/arceos` 覆寫。

或手動:

```sh
make esp
./qemu/run-x86_64.sh
./qemu/run-aarch64.sh
```

看圖形畫面(開啟 QEMU 視窗,關機後保留最後畫面):

```sh
make run-x86_64
make run-aarch64
```

可用 `QEMU_DISPLAY=gtk|sdl|none` 指定顯示後端(預設 `gtk`)。

## 驗證畫面

ArceOS helloworld 在 QEMU x86_64 上由 funuefi 以 Multiboot1 handoff 開機(serial console 的實際輸出,渲染為終端機樣式):

![ArceOS x86_64 hello world under funuefi](docs/images/arceos-x86_64-hello.png)

AeroTensor-G1 AI native OS 在 funuefi 下開機並完成 NPU GEMM demo(AArch64,`make ai-demo`):

![AeroTensor AI GEMM demo under funuefi](docs/images/aigemm-aarch64.png)

## 目錄結構

```
include/funuefi/        共用 header(console、file、mem、event、uefi)
src/
  main.c                efi_main:初始化與 M1/M3 demo
  arch/x86_64/entry.S   MS x64 ABI 入口
  arch/aarch64/entry.S  AAPCS64 入口
  lib/mem.c             freestanding mem* + pool/page 包裝
  lib/console.c         ConOut 包裝與格式化輸出
  lib/file.c            SimpleFileSystem 讀檔、列目錄
  lib/event.c           Stall、鍵盤等待
  lib/uefi.c            全域 gST/gBS/gRT
assets/loader/          ESP 上的示範設定檔
qemu/                   QEMU 啟動腳本與 ESP 目錄
ci/                     自動化煙霧測試
docs/                   技術筆記(ABI)
.github/workflows/      CI
```

## Roadmap

里程碑、驗收條件與每個動作的進度記錄見 [roadmap.md](./roadmap.md);完整規格見 [spec.md](./spec.md)。
