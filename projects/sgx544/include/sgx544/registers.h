#ifndef SGX544_REGISTERS_H
#define SGX544_REGISTERS_H

#include <stddef.h>
#include <stdint.h>

enum sgx544_evidence_level {
    SGX544_EVIDENCE_UNKNOWN = 0,
    SGX544_EVIDENCE_INFERRED = 1,
    SGX544_EVIDENCE_CONFIRMED_STATIC = 2,
    SGX544_EVIDENCE_CONFIRMED_HARDWARE = 3,
    SGX544_EVIDENCE_PUBLIC_REFERENCE = 4
};

struct sgx544_register_description {
    uint32_t offset;
    uint32_t observed_value;
    uint8_t width_bits;
    enum sgx544_evidence_level evidence;
    const char *name;
    const char *source;
    const char *note;
};

struct sgx544_bitfield_description {
    uint32_t register_offset;
    uint8_t lsb;
    uint8_t width;
    const char *name;
    const char *source;
    const char *note;
};

const struct sgx544_register_description *sgx544_registers(size_t *count);

/* External SGX544MP/A83T register table candidates. These are deliberately
 * separate from the P5200 observations because integration offsets differ. */
const struct sgx544_register_description *
sgx544_public_register_candidates(size_t *count);
const struct sgx544_bitfield_description *
sgx544_public_bitfield_candidates(size_t *count);

#endif
