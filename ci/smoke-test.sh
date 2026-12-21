#!/usr/bin/env bash
# Boot a staged image in QEMU and assert that the expected markers show up
# on the serial console.
#
# Usage: ci/smoke-test.sh <x86_64|aarch64>
set -euo pipefail

arch="${1:?usage: smoke-test.sh <x86_64|aarch64>}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

case "$arch" in
  x86_64)
    markers=("Hello from x86_64" "M4 menu selected" "test kernel stub running")
    qemu=qemu-system-x86_64
    runner="$ROOT/qemu/run-x86_64.sh"
    ;;
  aarch64)
    markers=("Hello from aarch64" "M4 menu selected" "test kernel stub running")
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
# timeout is expected; only the markers in the captured serial output matter.
# stdin is redirected because QEMU's stdio chardev stalls when stdin is a
# terminal while stdout is redirected to a file (as happens under `make test`).
timeout "${QEMU_TIMEOUT:-90}" "$runner" </dev/null >"$log" 2>&1 || true

failed=0
for marker in "${markers[@]}"; do
  if ! grep -q "$marker" "$log"; then
    echo "FAIL: $arch (marker '$marker' not found in $log)" >&2
    failed=1
  fi
done

if [[ "$failed" -ne 0 ]]; then
  tail -n 50 "$log" >&2 || true
  exit 1
fi

echo "PASS: $arch"
