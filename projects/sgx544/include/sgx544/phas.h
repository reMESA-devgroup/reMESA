// SPDX-License-Identifier: MIT
#ifndef SGX544_PHAS_H
#define SGX544_PHAS_H
#include "sgx544/stream.h"

/* Operand values in the units accepted by the P5200 GLES emitter.
 * dep is the caller selector. Flags are named by their high-word bits. */
struct sgx544_phas {
    uint32_t target, amount, dep, bit13, bit12, last, bit19, bit11;
};
/* Build the inline form observed at ELF VA 0x58311. */
enum sgx544_status sgx544_phas_inline(uint32_t base, uint32_t next,
                                      uint32_t units, struct sgx544_phas *out);
enum sgx544_status sgx544_phas_encode(const struct sgx544_phas *op,
                                      uint8_t *dst, size_t size);
enum sgx544_status sgx544_phas_decode(const uint8_t *src, size_t size,
                                      struct sgx544_phas *op);
enum sgx544_status sgx544_phas_translate(FILE *in, FILE *out, int assemble);
#endif
