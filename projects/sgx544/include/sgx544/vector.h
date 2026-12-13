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
/* Raw P5200 compiler type words used by one VEC4 MAD emitter path. */
struct sgx544_mad_raw_type_codes {
    uint32_t value[3];
};
enum sgx544_status sgx544_mad_insert(uint8_t *code, size_t size,
    const struct sgx544_mad_operands *args);
enum sgx544_status sgx544_mad_extract(const uint8_t *code, size_t size,
    struct sgx544_mad_operands *args);
enum sgx544_status sgx544_mad_type_fields_insert(uint8_t *code, size_t size,
    const struct sgx544_mad_raw_type_codes *types);
enum sgx544_status sgx544_mad_type_fields_extract(const uint8_t *code, size_t size,
    struct sgx544_mad_raw_type_codes *types);
/* Raw USEASM opcode selector and flags from the observed VEC4 MAD path. */
enum sgx544_status sgx544_vec4_mad_header_insert(uint8_t *code, size_t size,
    uint32_t raw_opcode, uint32_t flags);
/* Reproduces raw field transforms at VEC4 MAD record offsets +0x80/+0x58. */
enum sgx544_status sgx544_mad_raw_modifier_fields_insert(uint8_t *code, size_t size,
    uint32_t raw_flags, uint32_t raw_field_80, uint32_t raw_field_58);
/* Partial raw field codecs from libusc EncodeVecMovInstruction. */
enum sgx544_status sgx544_vec_mov_mode_selector_insert(uint8_t *code, size_t size,
    uint32_t raw_flags, unsigned mapping_variant);
/* Returns only the four-bit value extracted from raw flags, not a flags word. */
enum sgx544_status sgx544_vec_mov_mode_selector_extract(const uint8_t *code, size_t size,
    unsigned mapping_variant, uint32_t *raw_mode);
enum sgx544_status sgx544_vec_mov_opcode_field_insert(uint8_t *code, size_t size,
    uint32_t raw_opcode);
enum sgx544_status sgx544_vec_mov_opcode_field_extract(const uint8_t *code, size_t size,
    uint32_t *raw_opcode);
enum sgx544_status sgx544_vec_mov_raw_type_field_insert(uint8_t *code, size_t size,
    uint32_t raw_type, unsigned table_enabled);
enum sgx544_status sgx544_vec_mov_raw_type_field_extract(const uint8_t *code, size_t size,
    unsigned table_enabled, uint32_t *raw_type);

/* Partial raw type-class map and terminal extension fields from two shared
 * libusc operand helpers. No register-bank names are assigned. */
enum sgx544_status sgx544_vec_operand_selector_code_raw(
    uint32_t raw_type, uint32_t raw_tag, uint32_t raw_context_gate,
    uint32_t *selector_code);
enum sgx544_status sgx544_vec_operand_extension_fields_insert_raw(
    unsigned output_slot, uint32_t selector_code, unsigned auxiliary_present,
    uint32_t raw_auxiliary, uint32_t *selector_word, uint32_t *auxiliary_word);

/* P5200 libusc EncodeUnusedSource subset. The output words stay unnamed. */
enum sgx544_status sgx544_vec_encode_unused_source(unsigned argument,
    uint32_t *word_a, uint32_t *word_b);

/* Inserts a pre-mapped selector into the observed partial swizzle fields. */
enum sgx544_status sgx544_vec_swizzle_insert_raw(unsigned mode, unsigned selector,
    unsigned extended, unsigned source2_used, uint32_t *word_a, uint32_t *word_b);
#endif
