> **AI disclosure:** AI agents wrote this patch, its tests and this description, working under my direction.

Users calling `CsrMatrix<f64>::dot` in `scirs2-sparse` see 2.75x to 5.02x faster CSR matrix-vector multiplication on CPU in default release builds, implemented in pure safe Rust with zero `unsafe` code and no `std::arch` intrinsics (compliant with `SCIRS2_POLICY.md`).

## What users get

`CsrMatrix<f64>::dot` previously accumulated into `*result_val` one nonzero at a time with per-element `self.indices[j]` and `self.data[j]` bounds checks and a single serial `addsd` dependency chain. Slicing each row once and accumulating 4 elements per step via `chunks_exact(4)` removes inner `data`/`indices` bounds checks, keeps accumulators in registers, and breaks the 4-cycle floating-point addition latency chain.

Measured on an AMD Ryzen 9 7900X3D (x86-64 Linux), pinned to CPU 0 (`taskset -c 0`), with default `cargo build -p scirs2-sparse --release`:

| Matrix shape | Before | After | Change |
|---|---:|---:|---:|
| `1000 x 1000` (~16 nnz/row) | 33.0 us | 12.0 us | **2.75x** |
| `2000 x 2000` (~32 nnz/row) | 177.4 us | 45.8 us | **3.87x** |
| `2000 x 2000` (~64 nnz/row) | 426.2 us | 84.9 us | **5.02x** |
| `5000 x 5000` (~24 nnz/row) | 325.9 us | 112.5 us | **2.90x** |

Callers with fewer than 4 nonzeros per row execute only the scalar remainder loop and see no change. Callers of `CsrArray::dot_vector` or GPU SpMV see no change.

Cost: +52/-3 lines of pure safe Rust in `scirs2-sparse/src/csr.rs` (including unit test), zero `unsafe`, zero new dependencies, zero extra heap allocations.

## What changed

- `scirs2-sparse/src/csr.rs` (`CsrMatrix<f64>::dot`): slice `row_data` and `row_cols` per row, accumulate `chunks_exact(4)` into 4 independent accumulators `s0..s3`, reduce `(s0 + s1) + (s2 + s3)`, and finish the remainder loop. Add unit test `csr::tests::test_csr_dot_varied_row_lengths`.

## Testing

- `cargo test -p scirs2-sparse --release --lib csr::tests`: 18 passed, 0 failed, covering row lengths `0, 1, 2, 3, 4, 5, 7, 11, 16` against sequential summation within `1e-12` (max observed difference `<= 5.3e-15` from 4-way floating-point reassociation) (run).
- Planted-bug check: replacing `(s0 + s1) + (s2 + s3)` with `(s0 + s1) + (s2 + s0)` fails `csr::tests::test_csr_dot_varied_row_lengths` immediately (run).
- Non-x86 architectures: not tested (pure portable safe Rust).

## Proof

> **Proof scope:** the proofs cover our separate Rattle kernels, not this patch.

We proved our separate standalone Rattle baseline (`scirs_base::csr_spmv_base`) and 4-way striped `f64x4` (`scirs_opt::csr_spmv_opt`) kernels, together with the rational algebraic equivalence theorem `scirs_row_4way_with_tail_q` over `Q` (reusing `@rattle_dsp_proofs//dsp_core::dot_4way_eq_seq_q`, 0 axioms), via `bazel test //base:scirs_base_test //opt:scirs_opt_test`. The separate `rattle-opt` branch is local only and not published here.
