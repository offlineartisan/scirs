#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "../include/scirs_rattle.h"

static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

static int run_case(size_t rows, size_t cols, size_t nnz_per_row, int iters, int do_bench) {
    size_t nnz = rows * nnz_per_row;
    uint32_t* indptr = (uint32_t*)malloc((rows + 1) * sizeof(uint32_t));
    uint32_t* indices = (uint32_t*)malloc((nnz ? nnz : 1) * sizeof(uint32_t));
    double* data = (double*)malloc((nnz ? nnz : 1) * sizeof(double));
    double* x = (double*)malloc((cols ? cols : 1) * sizeof(double));
    double* yb = (double*)malloc((rows ? rows : 1) * sizeof(double));
    double* yo = (double*)malloc((rows ? rows : 1) * sizeof(double));

    uint64_t s = 0x123456789abcdef0ULL ^ (rows * 17ULL + nnz_per_row);
    indptr[0] = 0;
    for (size_t r = 0; r < rows; r++) {
        for (size_t k = 0; k < nnz_per_row; k++) {
            s = s * 6364136223846793005ULL + 1ULL;
            indices[r * nnz_per_row + k] = (uint32_t)((s >> 16) % cols);
            s = s * 6364136223846793005ULL + 1ULL;
            data[r * nnz_per_row + k] = ((double)(s >> 11) / (double)(1ULL << 53)) * 2.0 - 1.0;
        }
        indptr[r + 1] = (uint32_t)((r + 1) * nnz_per_row);
    }
    for (size_t c = 0; c < cols; c++) {
        s = s * 6364136223846793005ULL + 1ULL;
        x[c] = ((double)(s >> 11) / (double)(1ULL << 53)) * 2.0 - 1.0;
    }

    scirs_rattle_csr_spmv_base(rows, cols, nnz, indptr, rows + 1, indices, nnz, data, nnz, x, cols, yb, rows);
    scirs_rattle_csr_spmv_opt(rows, cols, nnz, indptr, rows + 1, indices, nnz, data, nnz, x, cols, yo, rows);

    double max_diff = 0.0;
    for (size_t r = 0; r < rows; r++) {
        double d = fabs(yb[r] - yo[r]);
        if (d > max_diff) max_diff = d;
    }
    if (max_diff > 1e-12) {
        fprintf(stderr, "MISMATCH (%zu x %zu, %zu nnz/r): max_diff=%g\n", rows, cols, nnz_per_row, max_diff);
        return 1;
    }
    if (do_bench) {
        double t0 = now_ns();
        for (int i = 0; i < iters; i++)
            scirs_rattle_csr_spmv_base(rows, cols, nnz, indptr, rows + 1, indices, nnz, data, nnz, x, cols, yb, rows);
        double db = (now_ns() - t0) / iters;
        t0 = now_ns();
        for (int i = 0; i < iters; i++)
            scirs_rattle_csr_spmv_opt(rows, cols, nnz, indptr, rows + 1, indices, nnz, data, nnz, x, cols, yo, rows);
        double do_ = (now_ns() - t0) / iters;
        printf("(%5zu x %5zu, %2zu nnz/r): rattle_base=%6.1fus rattle_opt=%6.1fus (%.2fx) max_diff=%.2e\n",
               rows, cols, nnz_per_row, db/1e3, do_/1e3, db/do_, max_diff);
    }
    free(indptr); free(indices); free(data); free(x); free(yb); free(yo);
    return 0;
}

int main(void) {
    if (run_case(0, 5, 0, 1, 0) != 0) return 1;
    if (run_case(7, 13, 3, 1, 0) != 0) return 1;
    if (run_case(15, 29, 7, 1, 0) != 0) return 1;
    if (run_case(1000, 1000, 16, 1000, 1) != 0) return 1;
    if (run_case(2000, 2000, 32, 400, 1) != 0) return 1;
    if (run_case(2000, 2000, 64, 200, 1) != 0) return 1;
    printf("PARITY_OK: all CSR SpMV shapes verified (max_diff <= 1e-12)\n");
    return 0;
}
