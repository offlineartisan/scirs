# Flow Ledger: `cool-japan/scirs` (`scirs2-sparse`)

## 1. Target & Policy Audit
- **Upstream:** `cool-japan/scirs` (`master` @ `d5c080e89fd0e277d80bf2d9e729eed05f08ee88`, tag `v0.6.6`)
- **Effective license:** Apache-2.0 (`LICENSE`). Non-copyleft.
- **AI policy:** None stated (`SCIRS2_POLICY.md` references `CLAUDE.md`).
- **SIMD policy (`SCIRS2_POLICY.md:269-275`):** Prohibits direct `std::arch` / custom SIMD in individual modules. Native patch is 100% pure safe Rust (`chunks_exact(4)`).
- **Open PR conflicts:** None (all 20 open PRs touch `scirs2-stats` only; zero touch `scirs2-sparse`).
- **Target kernel:** `CsrMatrix<f64>::dot` (`scirs2-sparse/src/csr.rs:743-761`).

## 2. Numerical Contract
- **Regime C (Algebraic equivalence over ℚ):** 4-way striped summation reassociates additions (`dot_4way_eq_seq_q` from `@rattle_dsp_proofs//dsp_core`), achieving `<= 5.3e-15` difference vs sequential `f64` summation.

## 3. Rattle Formal Verification (0 Axioms)
- `//base:scirs_base_test`: **PASSED** (0 axioms) — verifies `csr_row_dot_base` and `csr_spmv_base` reusing `@rattle_dsp_proofs//dsp_core` (`valid_csr`, `u32_at`, `fir_mac64`).
- `//opt:scirs_opt_test`: **PASSED** (0 axioms) — verifies 4-way `f64x4` `csr_row_dot_opt` + `csr_spmv_opt` and rational theorem `scirs_row_4way_with_tail_q` reusing `dsp_core::dot_4way_eq_seq_q`.
- `//:scirs_bridge` + `//:libscirs_rattle.so`: **BUILT & VERIFIED** (0 axioms, 0 `ud2` in kernel bodies, 0 `dup_scan.py` duplicates against `dsp_core`).
- **Planted-bug checks:**
  - Rattle: replacing `add64(s01, s23)` with `add64(s01, s01)` rejected by `bazel test //opt:scirs_opt_test`; clean body passed `--nocache_test_results`.
  - Native Rust: replacing `(s0 + s1) + (s2 + s3)` with `(s0 + s1) + (s2 + s0)` failed `csr::tests::test_csr_dot_varied_row_lengths`.

## 4. Direct FFI & End-to-End Rust Measurements
Host: AMD Ryzen 9 7900X3D (x86-64 Linux), pinned CPU-0 (`taskset -c 0`), default `cargo build -p scirs2-sparse --release`.

### Direct C FFI Parity & Microbenchmark (`gcc -O3 -ffp-contract=off`, pinned CPU-0)
- `PARITY_OK: all CSR SpMV shapes verified (max_diff <= 5.33e-15)`
- `(1000 x 1000, 16 nnz/r)`: `rattle_base=4.9us`, `rattle_opt=5.5us`
- `(2000 x 2000, 32 nnz/r)`: `rattle_base=20.9us`, `rattle_opt=20.4us`
- `(2000 x 2000, 64 nnz/r)`: `rattle_base=50.3us`, `rattle_opt=37.3us` (1.35x vs Rattle base; 5.74x vs native shipped)

### End-to-End Rust Benchmark (`CsrMatrix<f64>::dot`, `cargo build -p scirs2-sparse --release`, pinned CPU-0)
| Matrix Shape | Shipped (`master`) | Native 4-way Safe Rust | Speedup |
|---|---:|---:|---:|
| `1000 x 1000` (~16 nnz/row) | 33.0 us | 12.0 us | **2.75x** |
| `2000 x 2000` (~32 nnz/row) | 177.4 us | 45.8 us | **3.87x** |
| `2000 x 2000` (~64 nnz/row) | 426.2 us | 84.9 us | **5.02x** |
| `5000 x 5000` (~24 nnz/row) | 325.9 us | 112.5 us | **2.90x** |
