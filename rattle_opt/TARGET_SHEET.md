# Target Sheet: `cool-japan/scirs` (`scirs2-sparse`)

## 1. Repository & Policy Rules
- **Upstream:** `cool-japan/scirs` (base branch `master`, pinned HEAD `d5c080e89fd0e277d80bf2d9e729eed05f08ee88`, tag `v0.6.6`)
- **License:** Apache-2.0 (`LICENSE`). Non-copyleft.
- **AI Policy:** None stated (`SCIRS2_POLICY.md` references `CLAUDE.md`).
- **SIMD Policy (`SCIRS2_POLICY.md:269-275`):** Prohibits direct `std::arch` / custom SIMD intrinsics in individual modules. Therefore our native Rust optimization in `scirs2-sparse/src/csr.rs` MUST be 100% pure safe Rust (zero `unsafe`, zero `std::arch`).
- **Open PR conflicts:** None (all 20 open PRs touch `scirs2-stats` only; zero touch `scirs2-sparse`).

## 2. Target Kernel & Shipped Impact
- **Target:** `CsrMatrix<f64>::dot(&self, vec: &[f64]) -> SparseResult<Vec<f64>>` (`scirs2-sparse/src/csr.rs:743-761`).
- **Bottleneck:** Single scalar accumulator updated through `*result_val += self.data[j] * vec[col_idx]` with per-element `self.indices[j]` and `self.data[j]` bounds checks and a 4-cycle serial `addsd` dependency chain.
- **Optimization:** Pure safe Rust 4-way unrolled accumulation over `row_data.chunks_exact(4).zip(row_cols.chunks_exact(4))` into 4 independent accumulators `s0, s1, s2, s3` + pairwise reduction `(s0 + s1) + (s2 + s3)` + remainder loop, eliminating `data`/`indices` inner bounds checks and breaking the serial `addsd` latency chain while remaining 100% safe Rust (`SCIRS2_POLICY.md` compliant).

## 3. Numerical Contract
- **Regime C (Algebraic equivalence over ℚ):** 4-way striped summation reassociates additions (`dot_4way_eq_seq_q` from `@rattle_dsp_proofs//dsp_core`), achieving `<= 5e-15` difference vs sequential `f64` summation.
