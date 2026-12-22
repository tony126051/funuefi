# A2:自訂 QEMU(含 AeroTensor NPU/HBU 模型)

- **日期**: 2026-12-22
- **目的**: 建置帶有 `aerotensor-soc` 裝置的 `qemu-system-aarch64`,讓 funuefi 開機的 AeroTensor-G1 ArceOS 能存取真實的 MMIO 裝置模型(而非未映射位址)。
- **來源**: `aerotensorg1/qemu/hw/misc/aerotensor_soc.c`
- **工作目錄**(僅供參考,可換成任何有空間的路徑): `/tmp/opencode`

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

## 已知限制

- `aerotensor_soc.c` 目前只實作 HBU(屏障/加法樹)暫存器(`0x0`–`0x20`);NPU tile 陣列與 GEMM 引擎尚未建模。
- 因此 ai-gemm-demo 的 GEMM 結果目前來自 axcompute 的軟體模擬(`process_in_flight`);本文驗證的是 MMIO 通道、裝置映射與 doorbell。
- 自訂 QEMU 只建 `aarch64-softmmu`,且含上述四處本機修補,並非上游行為。
