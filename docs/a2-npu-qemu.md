# A2:自訂 QEMU(含 AeroTensor NPU/HBU 模型)

- **日期**: 2026-12-22
- **目的**: 建置帶有 `aerotensor-soc` 裝置的 `qemu-system-aarch64`,讓 funuefi 開機的 AeroTensor-G1 ArceOS 能存取真實的 MMIO 裝置模型(而非未映射位址)。
- **來源**: `aerotensorg1/qemu/hw/misc/aerotensor_soc.c`
- **工作目錄**(僅供參考,可換成任何有空間的路徑): `/tmp/opencode`

---

## 快速開始(自動化)

funuefi 的 `scripts/build-npu-qemu.sh` 已把下列所有步驟自動化:

```sh
make npu-qemu      # 建置到 build/qemu-npu/qemu-src/build/qemu-system-aarch64

make ai-demo-hw QEMU_NPU=$PWD/build/qemu-npu/qemu-src/build/qemu-system-aarch64
make ai-irq-demo QEMU_NPU=$PWD/build/qemu-npu/qemu-src/build/qemu-system-aarch64
```

以下為手動步驟的完整記錄,供除錯與理解使用。

---

## 階段 0:前置條件

- 主機: x86_64 Linux、4 核心、約 85 GB 可用空間
- 已有: `gcc`、`glib`(含 `pkg-config glib-2.0`)、`glib-compile-resources`、`python3`、`pkg-config`
- 缺少(階段 2 以 apt 下載 .deb 解壓到本地,不需 root): `ninja`、`pixman`、`flex`、`bison`、`python3-distlib`

## 階段 1:取得 QEMU 原始碼

選 v9.2.0(與裝置模型撰寫年代的 API 相容)。

```sh
git clone --depth 1 --branch v9.2.0 https://gitlab.com/qemu-project/qemu.git /tmp/opencode/qemu-src
```

## 階段 2:本機建置工具(無 root)

```sh
mkdir -p /tmp/opencode/qemu-deps/debs
cd /tmp/opencode/qemu-deps/debs
apt-get download ninja-build libpixman-1-dev libpixman-1-0 flex bison python3-distlib

cd ..
mkdir -p root
for d in debs/*.deb; do dpkg -x "$d" root; done
```

之後的環境變數:

```sh
export PATH=/tmp/opencode/qemu-deps/root/usr/bin:$PATH
export PKG_CONFIG_PATH=/tmp/opencode/qemu-deps/root/usr/lib/x86_64-linux-gnu/pkgconfig
export PYTHONPATH=/tmp/opencode/qemu-deps/root/usr/lib/python3/dist-packages
```

- `ninja`、`flex`、`bison` 在 `root/usr/bin`
- `pixman` 的 `.pc` 與標頭在 `root/usr/lib/x86_64-linux-gnu/pkgconfig`、`root/usr/include/pixman-1`
- `distlib` 是 QEMU `configure` 建立 venv 時需要的模組

## 階段 3:加入裝置模型

```sh
cp /home/tony/repo/projects/aerotensorg1/qemu/hw/misc/aerotensor_soc.c \
   /tmp/opencode/qemu-src/hw/misc/

cat >> /tmp/opencode/qemu-src/hw/misc/meson.build <<'EOF'

# AeroTensor-G1 NPU / HBU model
system_ss.add(files('aerotensor_soc.c'))
EOF
```

### 階段 3b:QEMU / 裝置模型必要修補

原檔在 QEMU 9.2 下無法用 `-device` 建立,共四處修正(裝置檔已同步回 `aerotensorg1`):

1. **`addr` property**(`hw/misc/aerotensor_soc.c`):sysbus 裝置沒有通用的 `addr` 屬性;新增 `DEFINE_PROP_UINT64("addr", ...)`,在 `realize` 時 `sysbus_mmio_map()`。
2. **`user_creatable = true`**(同上):sysbus 裝置預設不可由命令列建立。
3. **`virt` 允許清單**(`hw/arm/virt.c`):`machine_class_allow_dynamic_sysbus_dev(mc, "aerotensor-soc");`
4. **FDT binding**(`hw/core/sysbus-fdt.c`):`TYPE_BINDING("aerotensor-soc", no_fdt_node),`,否則 virt 產生 DT 時會 `exit(1)`。

另外在未建模的 tile 暫存器寫入加上 `LOG_GUEST_ERROR` 記錄(見階段 8)。

## 階段 4:configure(僅 AArch64 softmmu)

```sh
cd /tmp/opencode/qemu-src
./configure \
  --target-list=aarch64-softmmu \
  --disable-docs --disable-guest-agent \
  --disable-gtk --disable-sdl --disable-vnc --disable-opengl \
  --disable-werror --disable-plugins
```

## 階段 5:編譯

pixman 的 `.pc` 指向不存在的 `/usr/include/pixman-1`(Debian 套件 prefix 是 `/usr`,但解壓在別處),用環境變數補上實際路徑,不需重新 configure:

```sh
export C_INCLUDE_PATH=/tmp/opencode/qemu-deps/root/usr/include/pixman-1
export LIBRARY_PATH=/tmp/opencode/qemu-deps/root/usr/lib/x86_64-linux-gnu
ninja -C build
```

產物:`/tmp/opencode/qemu-src/build/qemu-system-aarch64`(`QEMU emulator version 9.2.0`)

## 階段 6:驗證裝置存在

```sh
/tmp/opencode/qemu-src/build/qemu-system-aarch64 -machine virt -device aerotensor-soc,help
```

輸出包含 `aerotensor-soc options:` 與 `sysbus-irq[0..15]`。

## 階段 7:以 NPU 裝置開機 AI demo

funuefi 端:

```sh
make ai-demo-hw QEMU_NPU=/tmp/opencode/qemu-src/build/qemu-system-aarch64
```

等同:

```sh
QEMU_ARGS="-device aerotensor-soc,addr=0x20000000" \
  PATH="/tmp/opencode/qemu-src/build:$PATH" \
  ./ci/smoke-test.sh aarch64 aigemm
```

結果:`PASS: aarch64/aigemm`

## 階段 8:硬體路徑證據

`-d unimp` 對此區間無效(virt 的 PCIe MMIO 視窗覆蓋 `0x20000000`,不會被記為 unassigned),改用裝置端的 guest-error 記錄:

```sh
QEMU_ARGS="-device aerotensor-soc,addr=0x20000000 -d guest_errors" \
  PATH="/tmp/opencode/qemu-src/build:$PATH" \
  ./ci/smoke-test.sh aarch64 aigemm

grep aerotensor build/qemu-aarch64-aigemm.log
```

輸出:

```
aerotensor-soc: write offset=0x100004 value=0x1
```

即 axcompute `ring_doorbell()` 對 `NPU_TILE_BASE + 0x04`(裝置基底 + `0x100004`)的寫入確實送達裝置模型,而非落入 PCIe MMIO 空洞。

## HBU 中斷驗證(`make ai-irq-demo`)

Guest 端:`aerotensorg1/arceos/examples/ai-npu-irq-demo`(建置需 `FEATURES=irq`)。

流程:註冊 GIC SPI handler → 寫 HBU `GROUP_CFG = 1` → 寫 `ARRIVE_PULSE = 0` → 裝置完成 reduction 並拉高 IRQ → handler 讀 `STATUS_MASK` 應答 → 主迴圈檢查 `reduce_cmd` bit 30。

```sh
make ai-irq-demo QEMU_NPU=/path/to/qemu-system-aarch64
```

輸出:

```
[NPU-IRQ] irq count   = 1
[NPU-IRQ] reduce_cmd = 0x40000000
[NPU-IRQ] status_mask = 0x0
[NPU-IRQ] PASS: HBU reduction interrupt verified
```

### 除錯中發現的三件事

1. **IRQ ID 對應**:QEMU GIC 的 gpio input index 是 SPI 編號(`input 0 = SPI 0 = ID 32`)。virt platform bus 從 SPI 112 起,所以 tile 0 = SPI 112 = **GIC ID 144**(不是 112)。G1 晶片本身的規劃是 SPI 64–79,與 QEMU 視窗不同。
2. **level-triggered IRQ 不能脈衝**:GIC 對 level-sensitive SPI 在電平拉低時不會保留 pending,裝置原本 `qemu_set_irq(1); qemu_set_irq(0);` 會被吞掉。改為裝置保持電平,guest 讀 `STATUS_MASK` 應答後才拉低。
3. **GICv2**:TCG 下 virt 預設 GICv2,ArceOS 用 `arm_gic_driver` v2;`FEATURES=irq` 才會初始化 GIC。

## NPU GEMM 引擎(項目 2)

裝置模型現在會解析 SQE、執行 FP16 GEMM 並回寫 CQE。

### 暫存器

| 位址 | 名稱 | 說明 |
| --- | --- | --- |
| `0x0100` | `SQ_BASE` | Submission Queue 實體位址(guest 設定) |
| `0x0108` | `CQ_BASE` | Completion Queue 實體位址 |
| `0x0110` | `QUEUE_DEPTH` | ring 深度 |
| `0x0118` | `DEVICE_MAGIC` | 唯讀:`0x41544E31`("ATN1"),guest 用來偵測裝置 |
| tile `0x100000 + i*0x10000` + `0x04` | `DOORBELL` | 寫入 sq_tail,裝置開始處理 |
| tile + `0x08` | `STATUS` | bit0 = done,bit1 = error;讀取會應答完成中斷 |
| `0x0120` | `SMMU_ENABLE` | 1 = 啟用 IOVA 轉換 |
| `0x0128` | `SMMU_TABLE` | 2 MiB 頁表實體位址 |
| `0x0130` | `SMMU_FAULT` | 轉換 fault 計數,寫 1 清除 |
| `0x0138` | `SMMU_IOVA_BASE` | 頁表覆蓋的 IOVA 起始 |

SQE(64B)/CQE(16B)格式與 `axcompute/src/device.rs` 相同。

### 流程

1. Guest 建立 2 MiB identity SMMU 頁表,只把頁表根與 IOVA base 以實體位址寫入裝置;SQ/CQ 深度一併寫入。
2. SQ/CQ 與 SQE 內的 A/B/C 位址全部維持核心 VA(IOVA),再敲 doorbell;guest 不再逐筆轉實體。
3. 裝置以 SMMU 轉換 SQ/CQ 與 A/B/C 位址,以 DMA 讀 SQE、讀矩陣、算 GEMM(含 ReLU)、寫回 C、把 CQE 寫到 CQ,設 `STATUS.done`,並拉高該 tile 的 IRQ。
4. Guest 的 tile IRQ handler 讀 `STATUS` 應答中斷並遞增完成計數;`wait_complete` 以 `wfe` 睡眠等待,`is_token_done` 只掃描已由中斷發布的 CQE。

沒有裝置時(`DEVICE_MAGIC` 讀不到),axcompute 維持原本的軟體 GEMM。

### 驗證

```sh
make ai-demo      # 軟體路徑: Compute path: software emulation
make ai-demo-hw   # 硬體模型: Compute path: AeroTensor hardware
```

兩者都必須通過 `Output verification PASSED: C[0..256] = 32.0`;硬體模式下 guest 不執行軟體 GEMM,結果由裝置 DMA 計算。

## 已知限制

- `aerotensor_soc.c` 已實作 HBU(含 IRQ)、tile doorbell/status、GEMM 引擎與完成中斷;尚未建模:多 tile 平行、SMMU 位址轉換、效能模型。
- 硬體模式下 CQ 的 head/tail 為自由遞增計數(由中斷 handler 發布),與軟體路徑的 ring 索引不同;同一開機只會走其中一條。
- 自訂 QEMU 只建 `aarch64-softmmu`,且含上述四處本機修補,並非上游行為。
