// SPDX-License-Identifier: MIT
#include "sgx544/pds_aux.h"

#include <stdint.h>
#include <string.h>

#define SLOT_MAX 0x30u
#define TERMINATOR 0xaf000000u

static enum sgx544_status
validate_slot(uint8_t slot)
{
    if (slot > SLOT_MAX - 2u || (slot & 1u) != 0)
        return SGX544_INVALID_LAYOUT;
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_aux_encode_pattern(enum sgx544_pds_aux_pattern pattern,
                              uint8_t slot_a, uint8_t slot_b,
                              uint32_t *word)
{
    enum sgx544_status status;
    uint32_t value;

    if (word == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (pattern == SGX544_PDS_AUX_PATTERN_TERMINATOR) {
        *word = TERMINATOR;
        return SGX544_OK;
    }
    status = validate_slot(slot_a);
    if (status != SGX544_OK)
        return status;

    switch (pattern) {
    case SGX544_PDS_AUX_PATTERN_7018113:
        value = 0x07018113u | ((uint32_t)(slot_a >> 1) << 18);
        break;
    case SGX544_PDS_AUX_PATTERN_7600BB3:
        value = 0x07600bb3u | ((uint32_t)(slot_a >> 1) << 12);
        break;
    case SGX544_PDS_AUX_PATTERN_7800006:
        value = 0x07800006u | ((uint32_t)(slot_a >> 1) << 12) | 0x220u;
        break;
    case SGX544_PDS_AUX_PATTERN_7000105:
        status = validate_slot(slot_b);
        if (status != SGX544_OK)
            return status;
        value = 0x07000105u |
                ((uint32_t)(slot_a >> 1) << 18) |
                ((uint32_t)(slot_b >> 1) << 12) | 0xa0u;
        break;
    case SGX544_PDS_AUX_PATTERN_TERMINATOR:
        /* Handled above. */
        return SGX544_INVALID_LAYOUT;
    default:
        return SGX544_UNKNOWN_ENCODING;
    }

    *word = value;
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_aux_decode_pattern(uint32_t word,
                              struct sgx544_pds_aux_pattern_fields *fields)
{
    struct sgx544_pds_aux_pattern_fields decoded;

    if (fields == NULL)
        return SGX544_INVALID_ARGUMENT;
    decoded.slot_a = 0;
    decoded.slot_b = 0;

    if (word == TERMINATOR) {
        decoded.pattern = SGX544_PDS_AUX_PATTERN_TERMINATOR;
    }
    else if ((word & ~0x007c0000u) == 0x07018113u) {
        decoded.pattern = SGX544_PDS_AUX_PATTERN_7018113;
        decoded.slot_a = (uint8_t)(((word >> 18) & 0x1fu) << 1);
    }
    else if ((word & ~0x0001f000u) == 0x07600bb3u) {
        decoded.pattern = SGX544_PDS_AUX_PATTERN_7600BB3;
        decoded.slot_a = (uint8_t)(((word >> 12) & 0x1fu) << 1);
    }
    else if ((word & ~0x0001f000u) == 0x07800226u) {
        decoded.pattern = SGX544_PDS_AUX_PATTERN_7800006;
        decoded.slot_a = (uint8_t)(((word >> 12) & 0x1fu) << 1);
    }
    else if ((word & ~0x007df000u) == 0x070001a5u) {
        decoded.pattern = SGX544_PDS_AUX_PATTERN_7000105;
        decoded.slot_a = (uint8_t)(((word >> 18) & 0x1fu) << 1);
        decoded.slot_b = (uint8_t)(((word >> 12) & 0x1fu) << 1);
    }
    else {
        return SGX544_UNKNOWN_ENCODING;
    }

    if (decoded.pattern != SGX544_PDS_AUX_PATTERN_TERMINATOR &&
        (validate_slot(decoded.slot_a) != SGX544_OK ||
         (decoded.pattern == SGX544_PDS_AUX_PATTERN_7000105 &&
          validate_slot(decoded.slot_b) != SGX544_OK)))
        return SGX544_INVALID_LAYOUT;

    *fields = decoded;
    return SGX544_OK;
}

static enum sgx544_status
reserve_slot(uint32_t *cursor, uint32_t width, uint32_t *slot)
{
    uint32_t start;

    if (cursor == NULL || slot == NULL || (width != 1u && width != 2u))
        return SGX544_INVALID_ARGUMENT;
    start = *cursor;
    if (width == 2u)
        start = (start + 1u) & ~1u;
    if (start > SLOT_MAX - width)
        return SGX544_INVALID_LAYOUT;
    *slot = start;
    *cursor = start + width;
    return SGX544_OK;
}

static uint32_t
plane_span(uint32_t count, uint32_t plane_base)
{
    if (count == 0u)
        return 0u;
    count -= 1u;
    return ((count & 1u) + plane_base) + (count >> 1) * 4u + 1u;
}

static enum sgx544_status
append_data(struct sgx544_pds_aux_result *result, uint32_t slot,
            uint32_t plane_base, uint32_t value)
{
    uint32_t index;

    if (result->data_write_count >= SGX544_PDS_AUX_MAX_DATA_WRITES)
        return SGX544_INVALID_LAYOUT;
    index = (slot & 1u) + (slot >> 1) * 4u + plane_base;
    if (index > UINT16_MAX)
        return SGX544_INVALID_LAYOUT;
    result->data_writes[result->data_write_count].dword_offset = (uint16_t)index;
    result->data_writes[result->data_write_count].value = value;
    result->data_write_count++;
    return SGX544_OK;
}

static enum sgx544_status
reserve_pair(uint32_t *cursor, uint32_t *slot)
{
    return reserve_slot(cursor, 2u, slot);
}

static enum sgx544_status
append_code(struct sgx544_pds_aux_result *result,
            enum sgx544_pds_aux_pattern pattern,
            uint8_t slot_a, uint8_t slot_b)
{
    uint32_t word;
    enum sgx544_status status;

    if (result->code_word_count >= SGX544_PDS_AUX_MAX_CODE_WORDS)
        return SGX544_INVALID_LAYOUT;
    status = sgx544_pds_aux_encode_pattern(pattern, slot_a, slot_b, &word);
    if (status != SGX544_OK)
        return status;
    result->code_words[result->code_word_count++] = word;
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_aux_emit(const struct sgx544_pds_aux_descriptor *descriptor,
                    uint8_t *destination, size_t capacity,
                    struct sgx544_pds_aux_result *result)
{
    struct sgx544_pds_aux_result tmp;
    uint32_t data_plane0 = 0;
    uint32_t data_plane1 = 0;
    uint32_t code_cursor = 0;
    uint32_t slot_a, slot_b;
    uint32_t count;
    size_t required;
    enum sgx544_status status;

    if (descriptor == NULL || destination == NULL || result == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (((uintptr_t)destination & 0x0fu) != 0u)
        return SGX544_INVALID_LAYOUT;
    if (descriptor->words[2] > 3u)
        return SGX544_INVALID_COUNT;

    memset(&tmp, 0, sizeof(tmp));
    count = descriptor->words[2];

    for (uint32_t pair = 0; pair < count; ++pair) {
        status = reserve_pair(&data_plane0, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a, pair == 2u ? 2u : 0u,
                             descriptor->words[3u + pair * 2u]);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a + 1u,
                             pair == 2u ? 2u : 0u,
                             descriptor->words[4u + pair * 2u]);
        if (status != SGX544_OK)
            return status;
    }

    if (descriptor->words[11] != 0u) {
        status = reserve_slot(&data_plane1, 1u, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a, 2u,
                             descriptor->words[12] << 8);
        if (status != SGX544_OK)
            return status;
    }

    if (descriptor->words[9] != 0u || descriptor->words[10] != 0u) {
        status = reserve_pair(&data_plane0, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a, 0u, descriptor->words[13]);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a + 1u, 0u, descriptor->words[14]);
        if (status != SGX544_OK)
            return status;
        status = reserve_slot(&data_plane1, 1u, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot_a, 2u, descriptor->words[15]);
        if (status != SGX544_OK)
            return status;
    }

    tmp.data_span_dwords = plane_span(data_plane0, 0u);
    count = plane_span(data_plane1, 2u);
    if (count > tmp.data_span_dwords)
        tmp.data_span_dwords = count;
    tmp.code_offset_bytes = ((size_t)tmp.data_span_dwords * 4u + 15u) & ~(size_t)15u;

    /* FUN_0006ea10 resets both slot cursors before emitting code words. */
    code_cursor = 0;
    for (uint32_t pair = 0; pair < descriptor->words[2]; ++pair) {
        enum sgx544_pds_aux_pattern pattern =
            (descriptor->words[2] == 3u && pair == 2u)
                ? SGX544_PDS_AUX_PATTERN_7600BB3
                : SGX544_PDS_AUX_PATTERN_7018113;
        status = reserve_pair(&code_cursor, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_code(&tmp, pattern, (uint8_t)slot_a, 0u);
        if (status != SGX544_OK)
            return status;
    }
    if (descriptor->words[11] != 0u) {
        status = reserve_pair(&code_cursor, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = append_code(&tmp, SGX544_PDS_AUX_PATTERN_7800006,
                             (uint8_t)slot_a, 0u);
        if (status != SGX544_OK)
            return status;
    }
    if (descriptor->words[9] != 0u || descriptor->words[10] != 0u) {
        status = reserve_pair(&code_cursor, &slot_a);
        if (status != SGX544_OK)
            return status;
        status = reserve_pair(&code_cursor, &slot_b);
        if (status != SGX544_OK)
            return status;
        status = append_code(&tmp, SGX544_PDS_AUX_PATTERN_7000105,
                             (uint8_t)slot_a, (uint8_t)slot_b);
        if (status != SGX544_OK)
            return status;
    }

    if (tmp.code_word_count >= SGX544_PDS_AUX_MAX_CODE_WORDS)
        return SGX544_INVALID_LAYOUT;
    tmp.code_words[tmp.code_word_count++] = TERMINATOR;
    if (tmp.code_offset_bytes > SIZE_MAX - tmp.code_word_count * 4u)
        return SGX544_INVALID_LAYOUT;
    required = tmp.code_offset_bytes + tmp.code_word_count * 4u;
    tmp.total_bytes = required;
    if (capacity < required)
        return SGX544_OUTPUT_TOO_SMALL;

    for (size_t i = 0; i < tmp.data_write_count; ++i) {
        size_t offset = (size_t)tmp.data_writes[i].dword_offset * 4u;
        if (offset > tmp.code_offset_bytes ||
            tmp.code_offset_bytes - offset < 4u)
            return SGX544_INVALID_LAYOUT;
    }

    for (size_t i = 0; i < tmp.data_write_count; ++i) {
        size_t offset = (size_t)tmp.data_writes[i].dword_offset * 4u;
        sgx544_write_le32(destination + offset, tmp.data_writes[i].value);
    }
    for (size_t i = 0; i < tmp.code_word_count; ++i)
        sgx544_write_le32(destination + tmp.code_offset_bytes + i * 4u,
                          tmp.code_words[i]);
    *result = tmp;
    return SGX544_OK;
}
