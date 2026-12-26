# Stored-order CSR multiplication

The patch uses the sequential multiply and add order modeled by the base Rattle kernel. Its contract assumes valid CSR storage and in-range indices. The separate opt kernel explores a four-way reduction with a rational identity. The latter can change binary64 rounding and is excluded from the proposed Rust change.

Run `RATTLE_DSP=/path/to/rattle bash rattle_opt/scripts/check.sh` from the checkout root. The run here used Rattle revision 2bf953f98f2ade10b7aca31f5a43814709d453fe.

For the native benchmark copy `rattle_opt/harness/measure_csr.rs` into `scirs2-sparse/examples/` on each revision, build with `cargo build --release -p scirs2-sparse --example measure_csr` and run `taskset -c 0 target/release/examples/measure_csr > scores.bits`. Compare the two stdout files with cmp. Standard error lists matrix size, entries per row and median nanoseconds over 51 calls. The matrices use a fixed pattern with distinct column indices within each row.
