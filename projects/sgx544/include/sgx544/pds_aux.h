// SPDX-License-Identifier: MIT
#ifndef SGX544_PDS_AUX_H
#define SGX544_PDS_AUX_H

#include "sgx544/stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_PDS_AUX_DESCRIPTOR_WORDS 16u
#define SGX544_PDS_AUX_MAX_DATA_WRITES 10u
#define SGX544_PDS_AUX_MAX_CODE_WORDS 6u

/* Raw inputs to the P5200 helper at GLES ELF VA 0x5ea10. Field meanings not
 * proven by its callers remain indexed dwords rather than semantic labels. */
struct sgx544_pds_aux_descriptor {
    uint32_t words[SGX544_PDS_AUX_DESCRIPTOR_WORDS];
};

/* These names identify emitter patterns only; they do not name PDS opcodes. */
enum sgx544_pds_aux_pattern {
    SGX544_PDS_AUX_PATTERN_7018113,
    SGX544_PDS_AUX_PATTERN_7600BB3,
    SGX544_PDS_AUX_PATTERN_7800006,
    SGX544_PDS_AUX_PATTERN_7000105,
    SGX544_PDS_AUX_PATTERN_TERMINATOR
};

struct sgx544_pds_aux_pattern_fields {
    enum sgx544_pds_aux_pattern pattern;
    uint8_t slot_a;
    uint8_t slot_b;
};

struct sgx544_pds_aux_data_write {
    uint16_t dword_offset;
    uint32_t value;
};

struct sgx544_pds_aux_result {
    uint32_t data_span_dwords;
    size_t code_offset_bytes;
    size_t total_bytes;
    size_t data_write_count;
    struct sgx544_pds_aux_data_write data_writes[SGX544_PDS_AUX_MAX_DATA_WRITES];
    size_t code_word_count;
    uint32_t code_words[SGX544_PDS_AUX_MAX_CODE_WORDS];
};

/* Encode/decode only the four observed word patterns and the literal stream
 * terminator. Slot numbers must match indices returned by the P5200 helper. */
enum sgx544_status sgx544_pds_aux_encode_pattern(
    enum sgx544_pds_aux_pattern pattern, uint8_t slot_a, uint8_t slot_b,
    uint32_t *word);
enum sgx544_status sgx544_pds_aux_decode_pattern(
    uint32_t word, struct sgx544_pds_aux_pattern_fields *fields);

/* Reproduce the known stores of FUN_0006ea10. The destination must be
 * 16-byte aligned. Bytes not written by the observed routine are preserved,
 * since the source does not establish their initial contents. */
enum sgx544_status sgx544_pds_aux_emit(
    const struct sgx544_pds_aux_descriptor *descriptor,
    uint8_t *destination, size_t capacity,
    struct sgx544_pds_aux_result *result);

#ifdef __cplusplus
}
#endif

#endif
