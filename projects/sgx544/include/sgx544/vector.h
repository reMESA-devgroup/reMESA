// SPDX-License-Identifier: MIT
#ifndef SGX544_VECTOR_H
#define SGX544_VECTOR_H
#include "sgx544/stream.h"

/* Caller selects the already identified emitter and mask conversion path. */
enum sgx544_vec_site { SGX544_VEC_MAD, SGX544_VEC_MOV };
enum sgx544_vec_mask_mode {
    SGX544_VEC_DIRECT, SGX544_VEC_LOW_PAIR, SGX544_VEC_F16_PAIRS,
    SGX544_VEC_FULL_ONLY
};
enum sgx544_status sgx544_vec_set_mask(uint8_t *code, size_t size,
    enum sgx544_vec_site site, enum sgx544_vec_mask_mode mode, unsigned lanes);
enum sgx544_status sgx544_vec_get_mask(const uint8_t *code, size_t size,
    enum sgx544_vec_site site, enum sgx544_vec_mask_mode mode, unsigned *lanes);
/* Normal six-bit number path only. Order: destination, src0, src1, src2.
 * Bank extension, where present, is the most significant selector bit. */
struct sgx544_mad_operands {
    uint8_t number[4], bank[4];
};
enum sgx544_status sgx544_mad_insert(uint8_t *code, size_t size,
    const struct sgx544_mad_operands *args);
enum sgx544_status sgx544_mad_extract(const uint8_t *code, size_t size,
    struct sgx544_mad_operands *args);
#endif
