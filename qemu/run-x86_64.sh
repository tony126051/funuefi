#!/usr/bin/env bash
# Boot the staged ESP with QEMU + OVMF (x86_64).
#
# Environment overrides:
#   OVMF_CODE  OVMF_VARS_TEMPLATE  OVMF_VARS
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ -z "${OVMF_CODE:-}" ]]; then
  for candidate in /usr/share/OVMF/OVMF_CODE_4M.fd \
                   /usr/share/OVMF/OVMF_CODE.fd \
                   /usr/share/ovmf/OVMF_CODE.fd; do
    if [[ -f "$candidate" ]]; then
      OVMF_CODE="$candidate"
      break
    fi
  done
fi

if [[ -z "${OVMF_VARS_TEMPLATE:-}" ]]; then
  for candidate in /usr/share/OVMF/OVMF_VARS_4M.fd \
                   /usr/share/OVMF/OVMF_VARS.fd \
                   /usr/share/ovmf/OVMF_VARS.fd; do
    if [[ -f "$candidate" ]]; then
      OVMF_VARS_TEMPLATE="$candidate"
      break
    fi
  done
fi

OVMF_VARS="${OVMF_VARS:-$ROOT/build/OVMF_VARS.fd}"

if [[ ! -f "${OVMF_CODE:-}" ]]; then
  echo "OVMF code not found (set OVMF_CODE)" >&2
  exit 1
fi
if [[ ! -f "${OVMF_VARS_TEMPLATE:-}" ]]; then
  echo "OVMF vars template not found (set OVMF_VARS_TEMPLATE)" >&2
  exit 1
fi

if [[ ! -f "$OVMF_VARS" ]]; then
  mkdir -p "$(dirname "$OVMF_VARS")"
  cp "$OVMF_VARS_TEMPLATE" "$OVMF_VARS"
fi

exec qemu-system-x86_64 \
  -machine q35 \
  -m 512M \
  -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE" \
  -drive "if=pflash,format=raw,file=$OVMF_VARS" \
  -drive "file=fat:rw:$ROOT/qemu/esp,format=raw,if=none,id=esp" \
  -device virtio-blk-pci,drive=esp \
  -serial stdio \
  -display "${QEMU_DISPLAY:-none}" \
  -no-reboot \
  "$@"
