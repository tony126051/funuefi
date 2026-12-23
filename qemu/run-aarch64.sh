#!/usr/bin/env bash
# Boot the staged ESP with QEMU + AAVMF (aarch64).
#
# Environment overrides:
#   AAVMF_CODE  AAVMF_VARS_TEMPLATE  AAVMF_VARS  QEMU_BIN
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ -z "${AAVMF_CODE:-}" ]]; then
  for candidate in /usr/share/AAVMF/AAVMF_CODE.fd \
                   /usr/share/AAVMF/AAVMF_CODE.4m.fd \
                   /usr/share/edk2/aarch64/QEMU_EFI.fd \
                   "$HOME/.local/share/funuefi/arm-tools/usr/share/AAVMF/AAVMF_CODE.fd"; do
    if [[ -f "$candidate" ]]; then
      AAVMF_CODE="$candidate"
      break
    fi
  done
fi

if [[ -z "${AAVMF_VARS_TEMPLATE:-}" ]]; then
  for candidate in /usr/share/AAVMF/AAVMF_VARS.fd \
                   /usr/share/AAVMF/AAVMF_VARS.4m.fd \
                   "$HOME/.local/share/funuefi/arm-tools/usr/share/AAVMF/AAVMF_VARS.fd"; do
    if [[ -f "$candidate" ]]; then
      AAVMF_VARS_TEMPLATE="$candidate"
      break
    fi
  done
fi

AAVMF_VARS="${AAVMF_VARS:-$ROOT/build/AAVMF_VARS.fd}"

if [[ ! -f "${AAVMF_CODE:-}" ]]; then
  echo "AAVMF code not found (set AAVMF_CODE)" >&2
  exit 1
fi
if [[ ! -f "${AAVMF_VARS_TEMPLATE:-}" ]]; then
  echo "AAVMF vars template not found (set AAVMF_VARS_TEMPLATE)" >&2
  exit 1
fi

if [[ ! -f "$AAVMF_VARS" ]]; then
  mkdir -p "$(dirname "$AAVMF_VARS")"
  cp "$AAVMF_VARS_TEMPLATE" "$AAVMF_VARS"
fi

exec "${QEMU_BIN:-qemu-system-aarch64}" \
  -machine virt \
  -cpu "${QEMU_CPU:-max}" \
  -m 1G \
  -drive "if=pflash,format=raw,readonly=on,file=$AAVMF_CODE" \
  -drive "if=pflash,format=raw,file=$AAVMF_VARS" \
  -drive "file=fat:rw:$ROOT/qemu/esp,format=raw,if=none,id=esp" \
  -device virtio-blk-pci,drive=esp \
  -serial stdio \
  -display "${QEMU_DISPLAY:-none}" \
  -no-reboot \
  "$@"
