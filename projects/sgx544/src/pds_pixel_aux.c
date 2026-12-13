// SPDX-License-Identifier: MIT
#include "sgx544/pds_pixel_aux.h"

#include <stdint.h>
#include <string.h>

#define SGX544_PDS_PIXEL_AUX_MAX_SLOT 0x5fu
#define SGX544_PDS_PIXEL_AUX_TERMINATOR 0xaf000000u

_Static_assert(sizeof(struct sgx544_pds_pixel_aux_vector_record) == 0x24u,
               "P5200 pixel vector records are 0x24 bytes");

enum sgx544_status
sgx544_pds_pixel_aux_build_vector_table(
    const struct sgx544_pds_pixel_aux_vector_record *records,
    size_t record_count, const uint32_t *constant_words,
    size_t constant_vec4_count, uint32_t *output_words,
    size_t output_vec4_capacity, size_t *written_vec4_count)
{
    if (written_vec4_count == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (record_count > SIZE_MAX / 4u ||
        record_count > SIZE_MAX / sizeof(*records))
        return SGX544_INVALID_COUNT;
    if (output_vec4_capacity < record_count)
        return SGX544_OUTPUT_TOO_SMALL;
    if (record_count != 0u &&
        (records == NULL || constant_words == NULL || output_words == NULL))
        return SGX544_INVALID_ARGUMENT;

    /* Validate all source indices before writing any output. */
    for (size_t i = 0; i < record_count; ++i) {
        size_t index = (size_t)records[i].index_1 +
                       (size_t)records[i].index_0 * 4u;
        if (index >= constant_vec4_count)
            return SGX544_INVALID_COUNT;
    }

    for (size_t i = 0; i < record_count; ++i) {
        size_t index = (size_t)records[i].index_1 +
                       (size_t)records[i].index_0 * 4u;
        const uint32_t *constants = constant_words + index * 4u;
        for (size_t component = 0; component < 4u; ++component) {
            output_words[i * 4u + component] =
                (records[i].mask_words[component] & constants[component]) |
                records[i].base_words[component];
        }
    }
    *written_vec4_count = record_count;
    return SGX544_OK;
}

static enum sgx544_status
reserve_word(uint32_t *cursor_a, uint32_t *cursor_b, uint8_t *slot)
{
    uint32_t old;
    uint32_t index;

    if (cursor_a == NULL || cursor_b == NULL || slot == NULL)
        return SGX544_INVALID_ARGUMENT;

    if ((*cursor_a >> 1) <= (*cursor_b >> 1)) {
        old = *cursor_a;
        *cursor_a = old + 1u;
        index = (old & 1u) + (old >> 1) * 4u;
    } else {
        old = *cursor_b;
        *cursor_b = old + 1u;
        index = (old & 1u) + 2u + (old >> 1) * 4u;
    }

    if (index > SGX544_PDS_PIXEL_AUX_MAX_SLOT)
        return SGX544_INVALID_LAYOUT;
    *slot = (uint8_t)index;
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_pixel_aux_encode_word(uint8_t mode, uint8_t slot,
                                uint32_t field_a, uint32_t field_b,
                                uint32_t *word)
{
    uint32_t row;
    uint32_t value;

    if (word == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (slot > SGX544_PDS_PIXEL_AUX_MAX_SLOT)
        return SGX544_INVALID_LAYOUT;

    row = (uint32_t)slot >> 2;
    if (mode == SGX544_PDS_PIXEL_AUX_WORD_MODE_2) {
        if ((slot & 2u) != 0u) {
            value = ((uint32_t)slot & 1u) != 0u ? 0x07000c02u
                                                   : 0x07000b02u;
            value |= (row << 12) | (field_a << 6) |
                     ((row + 1u) << 18) | (field_b << 4);
        } else {
            value = ((uint32_t)slot & 1u) != 0u ? 0x07000602u
                                                   : 0x07000102u;
            value |= (row << 18) | (row << 12) |
                     (field_a << 6) | (field_b << 4);
        }
    } else if (mode == SGX544_PDS_PIXEL_AUX_WORD_MODE_4) {
        uint32_t flag = field_a == 0u ? 0u : 0x40u;
        if ((slot & 2u) != 0u) {
            value = 0x07000804u | (row << 12) |
                    ((row + 1u) << 18) | (field_b << 4) | flag;
        } else {
            value = 0x07000004u | (row << 18) |
                    (row << 12) | (field_b << 4) | flag;
        }
    } else if (mode == SGX544_PDS_PIXEL_AUX_WORD_MODE_5 &&
               slot == 0u && field_a == 0u && field_b == 0u) {
        value = 0x070001b5u;
    } else {
        return SGX544_UNKNOWN_ENCODING;
    }

    *word = value;
    return SGX544_OK;
}

static enum sgx544_status
append_data(struct sgx544_pds_pixel_aux_result *result,
            uint8_t slot, uint32_t value)
{
    if (result->data_write_count >= SGX544_PDS_PIXEL_AUX_MAX_DATA_WRITES)
        return SGX544_INVALID_LAYOUT;
    result->data_writes[result->data_write_count].dword_offset = slot;
    result->data_writes[result->data_write_count].value = value;
    result->data_write_count++;
    return SGX544_OK;
}

static enum sgx544_status
append_code(struct sgx544_pds_pixel_aux_result *result, uint8_t kind,
            uint8_t slot, uint32_t field_a, uint32_t field_b)
{
    uint32_t word;
    enum sgx544_status status;

    if (result->code_word_count >= SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS)
        return SGX544_INVALID_LAYOUT;
    status = sgx544_pds_pixel_aux_encode_word(kind, slot, field_a,
                                             field_b, &word);
    if (status != SGX544_OK)
        return status;
    result->code_words[result->code_word_count] = word;
    result->code_word_kinds[result->code_word_count] = kind;
    result->code_word_count++;
    return SGX544_OK;
}

static uint32_t
plane_span(uint32_t count_a, uint32_t count_b)
{
    uint32_t span_a = 0u;
    uint32_t span_b = 0u;

    if (count_a != 0u) {
        uint32_t last = count_a - 1u;
        span_a = (last & 1u) + 1u + (last >> 1) * 4u;
    }
    if (count_b != 0u) {
        uint32_t last = count_b - 1u;
        span_b = (last & 1u) + 3u + (last >> 1) * 4u;
    }
    return span_a > span_b ? span_a : span_b;
}

enum sgx544_status
sgx544_pds_pixel_aux_emit(
    const struct sgx544_pds_pixel_aux_descriptor *descriptor,
    uint8_t *destination, size_t capacity,
    struct sgx544_pds_pixel_aux_result *result)
{
    struct sgx544_pds_pixel_aux_result tmp;
    uint8_t tags[SGX544_PDS_PIXEL_AUX_MAX_ENTRIES] = {0};
    uint8_t merged[SGX544_PDS_PIXEL_AUX_MAX_ENTRIES] = {0};
    uint32_t cursor_a = 0u;
    uint32_t cursor_b = 0u;
    uint32_t pending_slot = 0u;
    uint32_t next_slot = 0u;
    int pending = 0;
    uint8_t slot;
    size_t code_cursor;
    size_t data_bytes;
    enum sgx544_status status;
    uint8_t temporary[384u + 4u * SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS];

    if (descriptor == NULL || destination == NULL || result == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (((uintptr_t)destination & 0x0fu) != 0u)
        return SGX544_INVALID_LAYOUT;
    if (descriptor->entry_count > SGX544_PDS_PIXEL_AUX_MAX_ENTRIES)
        return SGX544_INVALID_COUNT;
    if (descriptor->entry_count != 0u && descriptor->entries == NULL)
        return SGX544_INVALID_ARGUMENT;

    memset(&tmp, 0, sizeof(tmp));
    for (size_t i = 0; i < 3u; ++i) {
        status = reserve_word(&cursor_a, &cursor_b, &slot);
        if (status != SGX544_OK)
            return status;
        status = append_data(&tmp, slot, descriptor->initial_words[i]);
        if (status != SGX544_OK)
            return status;
    }
    next_slot = cursor_a + cursor_b;

    for (size_t i = 0; i < descriptor->entry_count; ++i) {
        const struct sgx544_pds_pixel_aux_entry *entry =
            &descriptor->entries[i];
        if (entry->vector_index == SGX544_PDS_PIXEL_AUX_NO_VECTOR) {
            status = reserve_word(&cursor_a, &cursor_b, &slot);
            if (status != SGX544_OK)
                return status;
            status = append_data(&tmp, slot, entry->data_word);
            if (status != SGX544_OK)
                return status;
            tags[i] = 0u;
            if ((entry->data_word & 0x0fu) == 0x0fu) {
                pending = 1;
                pending_slot = slot;
            }
        } else {
#if SIZE_MAX <= UINT32_MAX
            if (entry->vector_index > (uint32_t)((SIZE_MAX - 3u) / 4u))
                return SGX544_INVALID_COUNT;
#endif
            size_t vector_index = (size_t)entry->vector_index;
            if (descriptor->vector_words == NULL ||
                vector_index >= descriptor->vector_count)
                return SGX544_INVALID_COUNT;

            if (pending) {
                uint32_t previous = 0u;
                for (size_t j = 0; j < tmp.data_write_count; ++j) {
                    if (tmp.data_writes[j].dword_offset == pending_slot)
                        previous = tmp.data_writes[j].value;
                }
                status = append_data(&tmp, (uint8_t)pending_slot,
                                     (previous & 0xfffff000u) |
                                     (entry->data_word & 0x00000fffu));
                if (status != SGX544_OK)
                    return status;
                if (i != 0u)
                    tags[i - 1u] = entry->byte_0x418;
                merged[i] = 1u;
                pending = 0;
            } else {
                status = reserve_word(&cursor_a, &cursor_b, &slot);
                if (status != SGX544_OK)
                    return status;
                status = append_data(&tmp, slot, entry->data_word);
                if (status != SGX544_OK)
                    return status;
                tags[i] = entry->byte_0x418;
            }

            for (size_t component = 0; component < 4u; ++component) {
                status = reserve_word(&cursor_a, &cursor_b, &slot);
                if (status != SGX544_OK)
                    return status;
                status = append_data(&tmp, slot,
                    descriptor->vector_words[vector_index * 4u + component]);
                if (status != SGX544_OK)
                    return status;
            }
        }
        next_slot = cursor_a + cursor_b;
    }

    tmp.data_span_dwords = plane_span(cursor_a, cursor_b);
    tmp.code_offset_bytes =
        ((size_t)tmp.data_span_dwords * 4u + 15u) & ~(size_t)15u;

    status = append_code(&tmp, SGX544_PDS_PIXEL_AUX_WORD_MODE_5,
                         0u, 0u, 0u);
    if (status != SGX544_OK)
        return status;
    code_cursor = 3u;
    for (size_t i = 0; i < descriptor->entry_count; ++i) {
        const struct sgx544_pds_pixel_aux_entry *entry =
            &descriptor->entries[i];
        if (entry->vector_index == SGX544_PDS_PIXEL_AUX_NO_VECTOR) {
            status = append_code(&tmp, SGX544_PDS_PIXEL_AUX_WORD_MODE_2,
                                 (uint8_t)code_cursor, tags[i],
                                 entry->byte_0x418);
            if (status != SGX544_OK)
                return status;
            code_cursor++;
        } else {
            if (!merged[i]) {
                status = append_code(&tmp,
                                     SGX544_PDS_PIXEL_AUX_WORD_MODE_2,
                                     (uint8_t)code_cursor, tags[i],
                                     entry->byte_0x418);
                if (status != SGX544_OK)
                    return status;
                code_cursor++;
            }
            status = append_code(&tmp, SGX544_PDS_PIXEL_AUX_WORD_MODE_4,
                                 (uint8_t)code_cursor, entry->word_0x518,
                                 entry->byte_0x498);
            if (status != SGX544_OK)
                return status;
            code_cursor += 4u;
        }
    }
    if (next_slot != code_cursor)
        return SGX544_INVALID_LAYOUT;

    if (tmp.code_word_count >= SGX544_PDS_PIXEL_AUX_MAX_CODE_WORDS)
        return SGX544_INVALID_LAYOUT;
    tmp.code_words[tmp.code_word_count] = SGX544_PDS_PIXEL_AUX_TERMINATOR;
    tmp.code_word_kinds[tmp.code_word_count] =
        SGX544_PDS_PIXEL_AUX_WORD_TERMINATOR;
    tmp.code_word_count++;

    data_bytes = tmp.code_offset_bytes;
    tmp.total_bytes = data_bytes + tmp.code_word_count * 4u;
    if (tmp.total_bytes > sizeof(temporary))
        return SGX544_INVALID_LAYOUT;
    if (tmp.total_bytes > capacity)
        return SGX544_OUTPUT_TOO_SMALL;

    memcpy(temporary, destination, tmp.total_bytes);
    for (size_t i = 0; i < tmp.data_write_count; ++i) {
        size_t offset = (size_t)tmp.data_writes[i].dword_offset * 4u;
        if (offset + 4u > data_bytes)
            return SGX544_INVALID_LAYOUT;
        sgx544_write_le32(temporary + offset, tmp.data_writes[i].value);
    }
    for (size_t i = 0; i < tmp.code_word_count; ++i)
        sgx544_write_le32(temporary + tmp.code_offset_bytes + i * 4u,
                          tmp.code_words[i]);

    memcpy(destination, temporary, tmp.total_bytes);
    *result = tmp;
    return SGX544_OK;
}
