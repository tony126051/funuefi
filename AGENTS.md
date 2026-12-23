# funuefi 專案指引

跨架構(x86_64 / AArch64)UEFI 開機載入器。C17 freestanding + 少量組語,無 libc。

- 規格:[spec.md](./spec.md)
- 路線圖與狀態:[roadmap.md](./roadmap.md)
- microharness:[harness/README.md](./harness/README.md)

## 開工前

1. 讀 `harness/README.md`(指揮鏈、工作循環、Gate)。
2. 只讀相關的 spec 章節與 roadmap 里程碑,不要一次載入整份文件。
3. 確認這次要滿足的 FR 編號(`spec.md` §5),寫進計畫。

## 常用指令

| 指令 | 用途 |
|---|---|
| `make headers` | 取得 EDK2 MdePkg headers(第一次) |
| `make all` | 建置雙架構 `build/BOOTX64.EFI`、`build/BOOTAA64.EFI` |
| `make lint` | shellcheck(`qemu/`、`ci/`、`scripts/`) |
| `make test` | QEMU 煙霧測試(雙架構 linux/elf) |
| `make verify` | 聚合:all → lint → test |
| `make ai-demo` | funuefi → AeroTensor ArceOS(軟體 GEMM) |
| `make ai-demo-hw` | 同上,GEMM 在 QEMU NPU 裝置模型(需 `QEMU_NPU`) |
| `make ai-irq-demo` | HBU 中斷路徑(需 `QEMU_NPU`) |
| `make npu-qemu` | 建置含 `aerotensor-soc` 的 `qemu-system-aarch64` |
| `make clean` | 清除 `build/` |

跨專案指令需另一個 repo:

```sh
AEROTENSOR_ARCEOS=../aerotensorg1/arceos make ai-demo
QEMU_NPU=$PWD/build/qemu-npu/qemu-src/build/qemu-system-aarch64 make ai-demo-hw
```

## 架構不變量(不得違反)

- 無 libc;EDK2 headers 之外不引入外部程式庫;compiler runtime 需要的 `mem*` 自行提供。
- 平台差異集中在 `src/arch/`;x86_64 與 AArch64 都必須能建置。
- `-Wall -Wextra -Werror`;不得為了變綠而停用警告。
- Handoff 時,bootloader 自己用到的記憶體(info/mmap 緩衝、kernel image)必須在目標 OS 的 memory map 標成 reserved。
- 每個動作都要記錄在 `roadmap.md` 的「進度記錄」;規格變更同步更新 `spec.md`。
- 產物目錄(`build/`、`qemu/esp/`、`third_party/`)不入版控。
- 自訂 QEMU 只存在本機建置;hardware demo 必須以 `QEMU_NPU` 明確指定。
