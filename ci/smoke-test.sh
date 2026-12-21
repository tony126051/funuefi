#!/usr/bin/env bash
# Boot a staged image in QEMU and assert that the M1 marker shows up on serial.
#
# Usage: ci/smoke-test.sh <x86_64|aarch64>
set -euo pipefail

arch="${1:?usage: smoke-test.sh <x86_64|aarch64>}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

case "$arch" in
  x86_64)
    marker="Hello from x86_64"
    qemu=qemu-system-x86_64
    runner="$ROOT/qemu/run-x86_64.sh"
    ;;
  aarch64)
    marker="Hello from aarch64"
    qemu=qemu-system-aarch64
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  *)
    echo "unknown architecture: $arch" >&2
    exit 2
    ;;
esac

if ! command -v "$qemu" >/dev/null 2>&1; then
  echo "SKIP: $qemu is not installed"
  exit 0
fi

log="$ROOT/build/qemu-$arch.log"
mkdir -p "$ROOT/build"

# QEMU keeps running after the application returns to the firmware, so the
# timeout is expected; only the marker in the captured serial output matters.
timeout "${QEMU_TIMEOUT:-90}" "$runner" >"$log" 2>&1 || true

if grep -q "$marker" "$log"; then
  echo "PASS: $arch"
else
  echo "FAIL: $arch (marker '$marker' not found in $log)" >&2
  tail -n 50 "$log" >&2 || true
  exit 1
fi
