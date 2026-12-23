#!/usr/bin/env bash
# Build qemu-system-aarch64 with the AeroTensor-G1 NPU/HBU device model.
#
# Environment overrides:
#   QEMU_VERSION            QEMU release tag (default: v9.2.0)
#   QEMU_WORK               build root (default: <repo>/build/qemu-npu)
#   AEROTENSOR_QEMU_DEVICE  path to aerotensor_soc.c
#                           (default: <repo>/../aerotensorg1/qemu/hw/misc/aerotensor_soc.c)
#   JOBS                    ninja parallelism (default: nproc)
#
# The result is printed at the end; pass it to `make ai-demo-hw QEMU_NPU=...`.
# Build dependencies missing from the host are downloaded as .deb packages
# and extracted into the work directory, so no root access is needed.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QEMU_VERSION="${QEMU_VERSION:-v9.2.0}"
WORK="${QEMU_WORK:-$ROOT/build/qemu-npu}"
SRC="$WORK/qemu-src"
DEPS="$WORK/deps"
DEVICE_SRC="${AEROTENSOR_QEMU_DEVICE:-$ROOT/../aerotensorg1/qemu/hw/misc/aerotensor_soc.c}"
JOBS="${JOBS:-$(nproc)}"

log() { printf 'npu-qemu: %s\n' "$*"; }

if [[ ! -f "$DEVICE_SRC" ]]; then
  echo "npu-qemu: device source not found: $DEVICE_SRC" >&2
  echo "npu-qemu: set AEROTENSOR_QEMU_DEVICE=/path/to/aerotensor_soc.c" >&2
  exit 1
fi

mkdir -p "$WORK"

# --- QEMU source -----------------------------------------------------------
if [[ ! -d "$SRC/.git" ]]; then
  log "cloning QEMU $QEMU_VERSION into $SRC"
  git clone --depth 1 --branch "$QEMU_VERSION" \
    https://gitlab.com/qemu-project/qemu.git "$SRC"
fi

# --- Build dependencies (no root) -----------------------------------------
need_host_deps() {
  ! { command -v ninja >/dev/null 2>&1 || [[ -x "$DEPS/usr/bin/ninja" ]]; } ||
    ! { command -v flex >/dev/null 2>&1 || [[ -x "$DEPS/usr/bin/flex" ]]; } ||
    ! { command -v bison >/dev/null 2>&1 || [[ -x "$DEPS/usr/bin/bison" ]]; } ||
    ! { pkg-config --exists pixman-1 || [[ -f "$DEPS/usr/include/pixman-1/pixman.h" ]]; } ||
    ! { python3 -c 'import distlib' >/dev/null 2>&1 ||
        [[ -d "$DEPS/usr/lib/python3/dist-packages/distlib" ]]; }
}

if need_host_deps; then
  log "extracting build dependencies into $DEPS"
  mkdir -p "$WORK/debs" "$DEPS"
  (
    cd "$WORK/debs"
    apt-get download ninja-build libpixman-1-dev libpixman-1-0 flex bison python3-distlib
  )
  for deb in "$WORK"/debs/*.deb; do
    dpkg -x "$deb" "$DEPS"
  done
fi

MULTIARCH="$(dpkg-architecture -qDEB_HOST_MULTIARCH 2>/dev/null || echo "$(uname -m)-linux-gnu")"
export PATH="$DEPS/usr/bin:$PATH"
export PKG_CONFIG_PATH="$DEPS/usr/lib/$MULTIARCH/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export PYTHONPATH="$DEPS/usr/lib/python3/dist-packages${PYTHONPATH:+:$PYTHONPATH}"
# The Debian pixman package points at /usr/include, which does not exist when
# it was extracted elsewhere; redirect the compiler and linker before configure.
export C_INCLUDE_PATH="$DEPS/usr/include/pixman-1${C_INCLUDE_PATH:+:$C_INCLUDE_PATH}"
export LIBRARY_PATH="$DEPS/usr/lib/$MULTIARCH${LIBRARY_PATH:+:$LIBRARY_PATH}"

# --- Device model integration (idempotent) --------------------------------
cp "$DEVICE_SRC" "$SRC/hw/misc/aerotensor_soc.c"

if ! grep -q aerotensor_soc.c "$SRC/hw/misc/meson.build"; then
  log "adding device to hw/misc/meson.build"
  cat >> "$SRC/hw/misc/meson.build" <<'EOF'

# AeroTensor-G1 NPU / HBU model
system_ss.add(files('aerotensor_soc.c'))
EOF
fi

# Allow the device as a dynamic sysbus device on the virt machine.
if ! grep -q '"aerotensor-soc"' "$SRC/hw/arm/virt.c"; then
  log "allowing aerotensor-soc on the virt machine"
  sed -i '/machine_class_allow_dynamic_sysbus_dev(mc, TYPE_VFIO_PLATFORM);/a\    machine_class_allow_dynamic_sysbus_dev(mc, "aerotensor-soc");' \
    "$SRC/hw/arm/virt.c"
  grep -q '"aerotensor-soc"' "$SRC/hw/arm/virt.c" || {
    echo "npu-qemu: failed to patch hw/arm/virt.c (anchor not found)" >&2
    exit 1
  }
fi

# Devices without an FDT binding are simply not described in the device tree.
if ! grep -q '"aerotensor-soc"' "$SRC/hw/core/sysbus-fdt.c"; then
  log "registering no_fdt_node binding"
  sed -i 's|    TYPE_BINDING(TYPE_RAMFB_DEVICE, no_fdt_node),|    TYPE_BINDING(TYPE_RAMFB_DEVICE, no_fdt_node),\n    TYPE_BINDING("aerotensor-soc", no_fdt_node),|' \
    "$SRC/hw/core/sysbus-fdt.c"
  grep -q '"aerotensor-soc"' "$SRC/hw/core/sysbus-fdt.c" || {
    echo "npu-qemu: failed to patch hw/core/sysbus-fdt.c (anchor not found)" >&2
    exit 1
  }
fi

# --- Configure / build -----------------------------------------------------
if [[ ! -f "$SRC/build/build.ninja" ]]; then
  log "configuring (aarch64-softmmu)"
  (
    cd "$SRC"
    ./configure \
      --target-list=aarch64-softmmu \
      --disable-docs --disable-guest-agent \
      --disable-gtk --disable-sdl --disable-vnc --disable-opengl \
      --disable-werror --disable-plugins
  )
fi

log "building with $JOBS jobs"
ninja -C "$SRC/build" -j "$JOBS" qemu-system-aarch64

log "done: $SRC/build/qemu-system-aarch64"
