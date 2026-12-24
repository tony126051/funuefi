#!/usr/bin/env bash
# Boot a staged image in QEMU and assert that the expected markers show up
# on the serial console.
#
# Usage: ci/smoke-test.sh <x86_64|aarch64> [linux|elf|aigemm|aigemm-hw|npuirq]
set -euo pipefail

arch="${1:?usage: smoke-test.sh <x86_64|aarch64> [linux|elf|aigemm|aigemm-hw|npuirq]}"
mode="${2:-linux}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
qemu="${QEMU_BIN:-qemu-system-$arch}"

case "$arch:$mode" in
  x86_64:linux)
    markers=("Hello from x86_64" "M4 menu selected" "test kernel stub running")
    runner="$ROOT/qemu/run-x86_64.sh"
    ;;
  x86_64:elf)
    markers=("Hello from x86_64" "M4 menu selected testos" "test OS running after ExitBootServices")
    runner="$ROOT/qemu/run-x86_64.sh"
    ;;
  aarch64:linux)
    markers=("Hello from aarch64" "M4 menu selected" "test kernel stub running")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  aarch64:elf)
    markers=("Hello from aarch64" "M4 menu selected testos" "test OS running after ExitBootServices")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  aarch64:aigemm)
    markers=("Compute path: software emulation" "Output verification PASSED: C[0..256] = 32.0" "[SUCCESS] AI GEMM Demo Completed")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  aarch64:aigemm-hw)
    markers=("Compute path: AeroTensor hardware" "Completion IRQs: 1" "Output verification PASSED: C[0..256] = 32.0" "SMMU: enabled, faults=0" "[SUCCESS] AI GEMM Demo Completed")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  aarch64:npuirq)
    markers=("[NPU-IRQ] PASS: HBU reduction interrupt verified")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  aarch64:mtile)
    markers=("all 4 tile CQEs verified" "completion IRQs = 4" "PASS: barrier released after 4 tiles")
    runner="$ROOT/qemu/run-aarch64.sh"
    ;;
  *)
    echo "unknown architecture/mode: $arch/$mode" >&2
    exit 2
    ;;
esac

if ! command -v "$qemu" >/dev/null 2>&1; then
  echo "SKIP: $qemu is not installed"
  exit 0
fi

log="$ROOT/build/qemu-$arch-$mode.log"
mkdir -p "$ROOT/build"
: >"$log"

# QEMU keeps running after the application returns to the firmware (and an OS
# payload never returns), so stop it as soon as every marker has been seen.
# stdin is redirected because QEMU's stdio chardev stalls when stdin is a
# terminal while stdout is redirected to a file (as happens under `make test`).
qemu_timeout="${QEMU_TIMEOUT:-90}"

# Extra QEMU arguments (e.g. "-device aerotensor-soc,addr=0x20000000").
# Deliberately unquoted for word splitting.
# shellcheck disable=SC2086
timeout "$qemu_timeout" "$runner" ${QEMU_ARGS:-} </dev/null >"$log" 2>&1 &
qemu_pid=$!

deadline=$((SECONDS + qemu_timeout))
while kill -0 "$qemu_pid" 2>/dev/null; do
  missing=0
  for marker in "${markers[@]}"; do
    grep -Fq "$marker" "$log" || missing=1
  done
  if [[ "$missing" -eq 0 ]]; then
    break
  fi
  if (( SECONDS >= deadline )); then
    break
  fi
  sleep 0.5
done

kill "$qemu_pid" 2>/dev/null || true
wait "$qemu_pid" 2>/dev/null || true

failed=0
for marker in "${markers[@]}"; do
  if ! grep -Fq "$marker" "$log"; then
    echo "FAIL: $arch/$mode (marker '$marker' not found in $log)" >&2
    failed=1
  fi
done

if [[ "$failed" -ne 0 ]]; then
  tail -n 50 "$log" >&2 || true
  exit 1
fi

echo "PASS: $arch/$mode"
