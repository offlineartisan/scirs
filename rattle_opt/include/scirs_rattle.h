#ifndef SCIRS_RATTLE_H
#define SCIRS_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void scirs_rattle_csr_spmv_base(
    size_t rows, size_t cols, size_t nnz,
    const uint32_t* indptr_ptr, size_t indptr_len,
    const uint32_t* indices_ptr, size_t indices_len,
    const double* data_ptr, size_t data_len,
    const double* x_ptr, size_t x_len,
    double* y_ptr, size_t y_len);

void scirs_rattle_csr_spmv_opt(
    size_t rows, size_t cols, size_t nnz,
    const uint32_t* indptr_ptr, size_t indptr_len,
    const uint32_t* indices_ptr, size_t indices_len,
    const double* data_ptr, size_t data_len,
    const double* x_ptr, size_t x_len,
    double* y_ptr, size_t y_len);

#ifdef __cplusplus
}
#endif

#endif /* SCIRS_RATTLE_H */
