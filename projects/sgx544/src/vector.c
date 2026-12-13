// SPDX-License-Identifier: MIT
#include "sgx544/vector.h"

/* Indexed by logical component mask, -1 denotes an unsupported combination. */
static const signed char map[][16] = {
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {0,1,2,3,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    {0,-1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,4,-1,-1,5},
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,15}
};
static const unsigned shift[] = {39, 24};

static enum sgx544_status
validate(const uint8_t *code, size_t size, enum sgx544_vec_site site,
         enum sgx544_vec_mask_mode mode)
{
    if (!code || (unsigned)site >= sizeof(shift)/sizeof(*shift) ||
        (unsigned)mode >= sizeof(map)/sizeof(*map))
        return SGX544_INVALID_ARGUMENT;
    return size < 8 ? SGX544_TRUNCATED : SGX544_OK;
}

enum sgx544_status
sgx544_vec_set_mask(uint8_t *code, size_t size, enum sgx544_vec_site site,
                    enum sgx544_vec_mask_mode mode, unsigned lanes)
{
    enum sgx544_status s = validate(code,size,site,mode);
    if (s) return s;
    if (lanes >= 16 || map[mode][lanes] < 0)
        return SGX544_INVALID_LAYOUT;
    unsigned b = shift[site] % 32;
    uint8_t *word = code + 4 * (shift[site] / 32);
    uint32_t value = sgx544_read_le32(word) & ~(15u << b);
    sgx544_write_le32(word, value | ((uint32_t)map[mode][lanes] << b));
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_get_mask(const uint8_t *code, size_t size, enum sgx544_vec_site site,
                    enum sgx544_vec_mask_mode mode, unsigned *lanes)
{
    enum sgx544_status s = validate(code,size,site,mode);
    if (s) return s;
    if (!lanes) return SGX544_INVALID_ARGUMENT;
    uint32_t value = sgx544_read_le32(code + 4 * (shift[site] / 32));
    int field = (value >> (shift[site] % 32)) & 15;
    for (unsigned i = 0; i < 16; ++i) {
        if (map[mode][i] == field) {
            *lanes = i;
            return SGX544_OK;
        }
    }
    return SGX544_INVALID_LAYOUT;
}

/* Positions in a little-endian instruction pair. */
static const struct {
    unsigned number, bank, width, extension;
} mad[4] = {
    {22, 32, 2, 51}, {12, 34, 1, 0},
    {6, 30, 2, 49}, {0, 28, 2, 48}
};

enum sgx544_status
sgx544_mad_insert(uint8_t *code, size_t size, const struct sgx544_mad_operands *args)
{
    if (!code || !args) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    uint64_t bits = sgx544_read_le32(code) |
                    ((uint64_t)sgx544_read_le32(code + 4) << 32);
    for (unsigned i = 0; i < 4; ++i) {
        unsigned width = mad[i].width;
        unsigned bank = args->bank[i];
        if (args->number[i] > 63 || bank >= (1u << (width + !!mad[i].extension)))
            return SGX544_INVALID_LAYOUT;
        uint64_t mask = (1u << width) - 1;
        bits &= ~((UINT64_C(63) << mad[i].number) | (mask << mad[i].bank));
        bits |= ((uint64_t)args->number[i] << mad[i].number) |
                ((bank & mask) << mad[i].bank);
        if (mad[i].extension) {
            bits &= ~(UINT64_C(1) << mad[i].extension);
            bits |= (uint64_t)(bank >> width) << mad[i].extension;
        }
    }
    sgx544_write_le32(code, (uint32_t)bits);
    sgx544_write_le32(code + 4, (uint32_t)(bits >> 32));
    return SGX544_OK;
}

enum sgx544_status
sgx544_mad_extract(const uint8_t *code, size_t size, struct sgx544_mad_operands *args)
{
    if (!code || !args) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    uint64_t bits = sgx544_read_le32(code) |
                    ((uint64_t)sgx544_read_le32(code + 4) << 32);
    for (unsigned i = 0; i < 4; ++i) {
        args->number[i] = (bits >> mad[i].number) & 63;
        args->bank[i] = (bits >> mad[i].bank) & ((1u << mad[i].width) - 1);
        if (mad[i].extension)
            args->bank[i] |= ((bits >> mad[i].extension) & 1) << mad[i].width;
    }
    return SGX544_OK;
}

/* Indexed by the three-bit selector written by EncodeVEC4MadInstruction. */
static const uint32_t mad_raw_type_codes[3][8] = {
    {0x000, 0x21a, 0x492, 0x6db, 0x688, 0x611, 0x6c8, 0x249},
    {0x000, 0x249, 0x492, 0x6db, 0x688, 0x448, 0x6c9, 0x68b},
    {0x000, 0x249, 0x492, 0x6db, 0x688, 0x6d0, 0x440, 0x488}
};

static int
mad_raw_type_encode(unsigned slot, uint32_t raw, uint32_t *selector)
{
    for (uint32_t i = 0; i < 8; ++i) {
        if (mad_raw_type_codes[slot][i] == raw) {
            *selector = i;
            return 1;
        }
    }
    return 0;
}

enum sgx544_status
sgx544_mad_type_fields_insert(uint8_t *code, size_t size,
    const struct sgx544_mad_raw_type_codes *types)
{
    if (!code || !types) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t selector[3];
    for (unsigned i = 0; i < 3; ++i) {
        if (!mad_raw_type_encode(i, types->value[i], &selector[i]))
            return SGX544_UNKNOWN_ENCODING;
    }

    uint32_t low = sgx544_read_le32(code);
    uint32_t high = sgx544_read_le32(code + 4);
    low = (low & ~UINT32_C(0x003c0000)) |
          ((selector[0] & 3u) << 18) | ((selector[1] & 3u) << 20);
    high = (high & ~UINT32_C(0x0020f000)) |
           ((selector[0] >> 2) << 21) | ((selector[1] >> 2) << 12) |
           (selector[2] << 13);
    sgx544_write_le32(code, low);
    sgx544_write_le32(code + 4, high);
    return SGX544_OK;
}

enum sgx544_status
sgx544_mad_type_fields_extract(const uint8_t *code, size_t size,
    struct sgx544_mad_raw_type_codes *types)
{
    if (!code || !types) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t low = sgx544_read_le32(code);
    uint32_t high = sgx544_read_le32(code + 4);
    uint32_t selector[3] = {
        ((low >> 18) & 3u) | (((high >> 21) & 1u) << 2),
        ((low >> 20) & 3u) | (((high >> 12) & 1u) << 2),
        (high >> 13) & 7u
    };
    struct sgx544_mad_raw_type_codes result;
    for (unsigned i = 0; i < 3; ++i)
        result.value[i] = mad_raw_type_codes[i][selector[i]];
    *types = result;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec4_mad_header_insert(uint8_t *code, size_t size,
    uint32_t raw_opcode, uint32_t flags)
{
    if (!code) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    if (raw_opcode != 0x116 && raw_opcode != 0x120)
        return SGX544_UNKNOWN_ENCODING;

    uint32_t mode = (flags & UINT32_C(0x1e000)) >> 13;
    uint32_t mode_selector;
    switch (mode) {
    case 0: mode_selector = 0; break;
    case 1: mode_selector = 1; break;
    case 3: mode_selector = 2; break;
    case 7: mode_selector = 3; break;
    default: return SGX544_UNKNOWN_ENCODING;
    }

    uint32_t word = sgx544_read_le32(code + 4);
    word &= ~UINT32_C(0x07900800);
    word |= (flags & 1u) << 23;
    word |= (flags & 4u) << 18;
    word |= (flags & 8u) << 8;
    word |= mode_selector << 24;
    if (raw_opcode == 0x120) word |= UINT32_C(0x04000000);
    sgx544_write_le32(code + 4, word);
    return SGX544_OK;
}

enum sgx544_status
sgx544_mad_raw_modifier_fields_insert(uint8_t *code, size_t size,
    uint32_t raw_flags, uint32_t raw_field_80, uint32_t raw_field_58)
{
    if (!code) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t field_58 = raw_field_58 ^ (raw_flags & 1u);
    uint32_t word = sgx544_read_le32(code + 4);
    word = (word & ~UINT32_C(0x00040078)) |
           ((raw_field_80 & 3u) << 3) | ((field_58 & 3u) << 5) |
           ((raw_flags & 2u) ? UINT32_C(0x00040000) : 0);
    sgx544_write_le32(code + 4, word);
    return SGX544_OK;
}

static const uint8_t vec_mov_mode_variant_zero[8] = {0, 1, 2, 5, 6, 3, 4, 7};
static const struct { uint16_t raw; uint8_t field; } vec_mov_raw_types[16] = {
    {0x000, 0x00}, {0x208, 0x40}, {0x240, 0x68}, {0x249, 0x08},
    {0x440, 0x38}, {0x488, 0x30}, {0x411, 0x60}, {0x492, 0x10},
    {0x688, 0x20}, {0x4c8, 0x48}, {0x642, 0x50}, {0x69a, 0x58},
    {0x6d1, 0x28}, {0x6d0, 0x70}, {0x6db, 0x18}, {0xa88, 0x78}
};

enum sgx544_status
sgx544_vec_mov_mode_selector_insert(uint8_t *code, size_t size,
    uint32_t raw_flags, unsigned mapping_variant)
{
    if (!code) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t input = (raw_flags & UINT32_C(0x1e000)) >> 13;
    uint32_t selector;
    if (mapping_variant == 0) {
        if (input >= 8) return SGX544_UNKNOWN_ENCODING;
        selector = vec_mov_mode_variant_zero[input];
    } else {
        if (input >= 4) return SGX544_UNKNOWN_ENCODING;
        selector = input;
    }

    uint32_t word = sgx544_read_le32(code + 4);
    word = (word & ~UINT32_C(0x07000000)) | (selector << 24);
    sgx544_write_le32(code + 4, word);
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_mov_mode_selector_extract(const uint8_t *code, size_t size,
    unsigned mapping_variant, uint32_t *raw_mode)
{
    if (!code || !raw_mode) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t selector = (sgx544_read_le32(code + 4) >> 24) & 7u;
    uint32_t mode;
    if (mapping_variant == 0) {
        mode = 0;
        while (mode < 8 && vec_mov_mode_variant_zero[mode] != selector) ++mode;
        if (mode == 8) return SGX544_UNKNOWN_ENCODING;
    } else {
        if (selector >= 4) return SGX544_UNKNOWN_ENCODING;
        mode = selector;
    }
    *raw_mode = mode;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_mov_opcode_field_insert(uint8_t *code, size_t size,
    uint32_t raw_opcode)
{
    if (!code) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t field;
    switch (raw_opcode) {
    case 0x113: field = 0; break;
    case 0x114: field = UINT32_C(0x00004000); break;
    case 0x115: field = UINT32_C(0x00008000); break;
    default: return SGX544_UNKNOWN_ENCODING;
    }
    uint32_t word = sgx544_read_le32(code + 4);
    word = (word & ~UINT32_C(0x0000c000)) | field;
    sgx544_write_le32(code + 4, word);
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_mov_opcode_field_extract(const uint8_t *code, size_t size,
    uint32_t *raw_opcode)
{
    if (!code || !raw_opcode) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;

    uint32_t field = (sgx544_read_le32(code + 4) >> 14) & 3u;
    uint32_t opcode;
    switch (field) {
    case 0: opcode = 0x113; break;
    case 1: opcode = 0x114; break;
    case 2: opcode = 0x115; break;
    default: return SGX544_UNKNOWN_ENCODING;
    }
    *raw_opcode = opcode;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_mov_raw_type_field_insert(uint8_t *code, size_t size,
    uint32_t raw_type, unsigned table_enabled)
{
    if (!code) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    if (table_enabled > 1) return SGX544_INVALID_ARGUMENT;

    if (!table_enabled && raw_type != 0x688)
        return SGX544_UNKNOWN_ENCODING;

    uint32_t field = UINT32_MAX;
    for (size_t i = 0; i < sizeof(vec_mov_raw_types)/sizeof(vec_mov_raw_types[0]); ++i) {
        if (vec_mov_raw_types[i].raw == raw_type) {
            field = vec_mov_raw_types[i].field;
            break;
        }
    }
    if (field == UINT32_MAX) return SGX544_UNKNOWN_ENCODING;

    uint32_t word = sgx544_read_le32(code + 4);
    word = (word & ~UINT32_C(0x00000078)) | field;
    sgx544_write_le32(code + 4, word);
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_mov_raw_type_field_extract(const uint8_t *code, size_t size,
    unsigned table_enabled, uint32_t *raw_type)
{
    if (!code || !raw_type) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    if (table_enabled > 1) return SGX544_INVALID_ARGUMENT;

    uint32_t field = sgx544_read_le32(code + 4) & UINT32_C(0x78);
    uint32_t raw = UINT32_MAX;
    for (size_t i = 0; i < sizeof(vec_mov_raw_types)/sizeof(vec_mov_raw_types[0]); ++i) {
        if (vec_mov_raw_types[i].field == field) {
            raw = vec_mov_raw_types[i].raw;
            break;
        }
    }
    if (raw == UINT32_MAX || (!table_enabled && raw != 0x688))
        return SGX544_UNKNOWN_ENCODING;
    *raw_type = raw;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_operand_selector_code_raw(uint32_t raw_type, uint32_t raw_tag,
                                    uint32_t raw_context_gate,
                                    uint32_t *selector_code)
{
    uint32_t code;

    if (selector_code == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (raw_tag != 0u)
        return SGX544_UNKNOWN_ENCODING;

    switch (raw_type) {
    case 0u: code = 0u; break;
    case 1u: code = 1u; break;
    case 2u: code = 2u; break;
    case 4u:
        if (raw_context_gate == 0u)
            return SGX544_UNKNOWN_ENCODING;
        code = 2u;
        break;
    case 5u:
        if (raw_context_gate == 0u)
            return SGX544_UNKNOWN_ENCODING;
        code = 1u;
        break;
    default: return SGX544_UNKNOWN_ENCODING;
    }

    *selector_code = code;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_operand_extension_fields_insert_raw(
    unsigned output_slot, uint32_t selector_code, unsigned auxiliary_present,
    uint32_t raw_auxiliary, uint32_t *selector_word, uint32_t *auxiliary_word)
{
    unsigned shift;

    if (selector_word == NULL || auxiliary_word == NULL || auxiliary_present > 1u)
        return SGX544_INVALID_ARGUMENT;
    if (output_slot == 2u)
        shift = 30u;
    else if (output_slot == 3u)
        shift = 28u;
    else
        return SGX544_UNKNOWN_ENCODING;
    if (selector_code > 3u)
        return SGX544_UNKNOWN_ENCODING;

    *selector_word |= selector_code << shift;
    if (auxiliary_present != 0u)
        *auxiliary_word |= raw_auxiliary;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_encode_unused_source(unsigned argument, uint32_t *word_a, uint32_t *word_b)
{
    if (!word_a || !word_b) return SGX544_INVALID_ARGUMENT;

    uint32_t mask_a, mask_b;
    if (argument == 1) {
        mask_a = UINT32_C(0x80000000);
        mask_b = UINT32_C(0x00020000);
    } else if (argument == 2) {
        mask_a = UINT32_C(0x20000000);
        mask_b = UINT32_C(0x00010000);
    } else {
        return SGX544_INVALID_LAYOUT;
    }

    *word_a |= mask_a;
    *word_b |= mask_b;
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_swizzle_insert_raw(unsigned mode, unsigned selector,
    unsigned extended, unsigned source2_used, uint32_t *word_a, uint32_t *word_b)
{
    if (!word_a || !word_b || extended > 1 || source2_used > 1)
        return SGX544_INVALID_ARGUMENT;
    if (selector > 15) return SGX544_INVALID_LAYOUT;
    if (mode == 2) return SGX544_UNKNOWN_ENCODING;

    uint32_t mask_a = 0;
    uint32_t mask_b;
    switch (mode) {
    case 0:
        if (extended) return SGX544_INVALID_LAYOUT;
        mask_b = (uint32_t)selector << 6;
        break;
    case 1:
        mask_b = ((uint32_t)selector << 2) | (extended ? UINT32_C(0x00100000) : 0);
        break;
    case 3:
        if (extended && source2_used) return SGX544_INVALID_LAYOUT;
        mask_b = (uint32_t)selector << 16;
        if (extended) mask_a = UINT32_C(0x00008000);
        break;
    default:
        return SGX544_INVALID_LAYOUT;
    }

    *word_a |= mask_a;
    *word_b |= mask_b;
    return SGX544_OK;
}
