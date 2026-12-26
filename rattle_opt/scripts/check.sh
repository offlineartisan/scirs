#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
RATTLE_OPT="$ROOT/rattle_opt"
RATTLE_DSP="${RATTLE_DSP:-$HOME/rattle}"
DISK_CACHE="${RATTLE_BAZEL_DISK_CACHE:-$HOME/.cache/rattle-bazel-disk-cache}"

echo "=== 1. Rattle formal proof & test check (0 axioms) ==="
(
  cd "$RATTLE_OPT"
  bazel test \
    --disk_cache="$DISK_CACHE" \
    --override_module=rattle="$RATTLE_DSP/rattle" \
    --override_module=rattle_dsp_proofs="$RATTLE_DSP/proofs" \
    //base:scirs_base_test //opt:scirs_opt_test
  bazel build \
    --disk_cache="$DISK_CACHE" \
    --override_module=rattle="$RATTLE_DSP/rattle" \
    --override_module=rattle_dsp_proofs="$RATTLE_DSP/proofs" \
    //:scirs_bridge //:libscirs_rattle.so
)

echo "=== 2. Direct C FFI parity & pinned CPU-0 microbenchmark ==="
mkdir -p "$RATTLE_OPT/build"
SO_DIR="$RATTLE_OPT/bazel-bin"
gcc -O3 -ffp-contract=off \
  -o "$RATTLE_OPT/build/test_rattle_ffi" \
  "$RATTLE_OPT/harness/test_rattle_ffi.c" \
  -L"$SO_DIR" -Wl,-rpath,"$SO_DIR" -lscirs_rattle -lm
taskset -c 0 "$RATTLE_OPT/build/test_rattle_ffi"
