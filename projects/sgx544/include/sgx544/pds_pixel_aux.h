// SPDX-License-Identifier: MIT
#ifndef SGX544_PDS_PIXEL_AUX_H
#define SGX544_PDS_PIXEL_AUX_H

#include "sgx544/stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_PDS_PIXEL_AUX_MAX_ENTRIES 128u
#define SGX544_PDS_PIXEL_AUX_MAX_DATA_WRITES \
    (3u + 5u * SGX544_PDS_PIXEL_AUX_MAX_ENTRIES)
#define SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS \
    (2u + 2u * SGX544_PDS_PIXEL_AUX_MAX_ENTRIES)
#define SGX544_PDS_PIXEL_AUX_NO_VECTOR UINT32_MAX

/* Values observed at offsets in FUN_0006f080's input descriptor. The field
 * labels are offsets, not architectural names or PDS operand semantics. */
struct sgx544_pds_pixel_aux_entry {
    uint32_t data_word;       /* descriptor dword [6 + i] */
    uint32_t vector_index;    /* descriptor dword [0x86 + i], or NO_VECTOR */
    uint32_t word_0x518;      /* descriptor dword [0x146 + i] */
    uint8_t byte_0x418;       /* descriptor byte 0x418 + i */
    uint8_t byte_0x498;       /* descriptor byte 0x498 + i */
};

struct sgx544_pds_pixel_aux_descriptor {
    uint32_t initial_words[3]; /* descriptor dwords [2..4] */
    const struct sgx544_pds_pixel_aux_entry *entries;
    size_t entry_count;        /* descriptor dword [5], bounded by host API */
    const uint32_t *vector_words; /* param_1, four dwords per vector_index */
    size_t vector_count;
};

/* Normalized view of the 0x24-byte records consumed by FUN_000686a0. Field
 * names describe the observed byte positions and bitwise operation, not
 * uniform/attribute semantics. */
struct sgx544_pds_pixel_aux_vector_record {
    uint16_t index_0;          /* record +0x00 */
    uint16_t index_1;          /* record +0x02 */
    uint32_t base_words[4];    /* record +0x04..+0x10 */
    uint32_t mask_words[4];    /* record +0x14..+0x20 */
};

enum sgx544_pds_pixel_aux_word_kind {
    SGX544_PDS_PIXEL_AUX_WORD_MODE_2 = 2,
    SGX544_PDS_PIXEL_AUX_WORD_MODE_4 = 4,
    SGX544_PDS_PIXEL_AUX_WORD_MODE_5 = 5,
    SGX544_PDS_PIXEL_AUX_WORD_TERMINATOR = 0xff
};

struct sgx544_pds_pixel_aux_data_write {
    uint16_t dword_offset;
    uint32_t value;
};

struct sgx544_pds_pixel_aux_result {
    uint32_t data_span_dwords;
    size_t code_offset_bytes;
    size_t total_bytes;
    size_t data_write_count;
    struct sgx544_pds_pixel_aux_data_write
        data_writes[SGX544_PDS_PIXEL_AUX_MAX_DATA_WRITES];
    size_t code_word_count;
    uint32_t code_words[SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS];
    uint8_t code_word_kinds[SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS];
};

/* Reproduces only FUN_0006e640's observed mode values 2, 4 and the one mode-5
 * setup word used by FUN_0006f080. These are raw word encodings, not PDS ISA
 * mnemonics. */
enum sgx544_status sgx544_pds_pixel_aux_encode_word(
    uint8_t mode, uint8_t slot, uint32_t field_a, uint32_t field_b,
    uint32_t *word);

/* Reproduces FUN_000686a0's vector-table transform:
 * result[i][c] = mask[i][c] & constants[index_1 + 4*index_0][c]
 *                 | base[i][c].
 * Counts and pointers describe host buffers; this API does not mutate its
 * inputs or infer the records' hardware meaning. */
enum sgx544_status sgx544_pds_pixel_aux_build_vector_table(
    const struct sgx544_pds_pixel_aux_vector_record *records,
    size_t record_count, const uint32_t *constant_words,
    size_t constant_vec4_count, uint32_t *output_words,
    size_t output_vec4_capacity, size_t *written_vec4_count);

/* Reproduces the observed data placement and code-word emission of
 * FUN_0006f080. The destination must be 16-byte aligned. Unwritten data and
 * alignment-gap bytes are preserved, because the source routine does not
 * initialize them. Descriptor semantics and the emitted words' hardware
 * execution are not established. */
enum sgx544_status sgx544_pds_pixel_aux_emit(
    const struct sgx544_pds_pixel_aux_descriptor *descriptor,
    uint8_t *destination, size_t capacity,
    struct sgx544_pds_pixel_aux_result *result);

#ifdef __cplusplus
}
#endif

#endif
