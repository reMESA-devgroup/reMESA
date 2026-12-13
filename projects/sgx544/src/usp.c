/* SPDX-License-Identifier: MIT */
#include "sgx544/usp.h"

#include "sgx544/stream.h"

#include <string.h>

static uint16_t
read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static enum sgx544_usp_status
skip_array(size_t size, size_t *cursor, size_t count, size_t stride,
           size_t *offset, size_t *byte_count)
{
    size_t bytes_needed;

    if (stride != 0 && count > SIZE_MAX / stride)
        return SGX544_USP_BAD_SIZE;
    bytes_needed = count * stride;
    if (*cursor > size || bytes_needed > size - *cursor)
        return SGX544_USP_TRUNCATED;
    if (offset != NULL)
        *offset = *cursor;
    if (byte_count != NULL)
        *byte_count = bytes_needed;
    *cursor += bytes_needed;
    return SGX544_USP_OK;
}

static size_t
bitmap_word_count(uint16_t bit_count)
{
    return ((size_t)bit_count + 31u) / 32u;
}

static enum sgx544_usp_status
parse_type1(const uint8_t *bytes, size_t size, size_t *cursor,
            struct sgx544_usp_view *out)
{
    size_t fixed_offset = *cursor;
    uint32_t first_word;
    uint32_t word_count;
    uint32_t record_b_count;
    uint16_t record_a_count;
    uint16_t record_c_count;
    uint16_t short_record_count;
    uint16_t bitmap_a_bits;
    uint16_t bitmap_bits;
    uint16_t pair_count;
    enum sgx544_usp_status status;

    if (fixed_offset > size || SGX544_USP_TAG1_FIXED_BYTES > size - fixed_offset)
        return SGX544_USP_TRUNCATED;

    /* Raw count-bearing fields in the 124-byte type-1 fixed header. */
    first_word = sgx544_read_le32(bytes + fixed_offset);
    word_count = sgx544_read_le32(bytes + fixed_offset + 24u);
    record_a_count = read_le16(bytes + fixed_offset + 62u);
    record_c_count = read_le16(bytes + fixed_offset + 64u);
    record_b_count = sgx544_read_le32(bytes + fixed_offset + 66u);
    short_record_count = read_le16(bytes + fixed_offset + 70u);
    bitmap_a_bits = read_le16(bytes + fixed_offset + 114u);
    bitmap_bits = read_le16(bytes + fixed_offset + 116u);
    pair_count = read_le16(bytes + fixed_offset + 118u);
    *cursor += SGX544_USP_TAG1_FIXED_BYTES;

    out->word_array_count = word_count;
    status = skip_array(size, cursor, word_count, 4u,
                        &out->word_array_offset, NULL);
    if (status != SGX544_USP_OK)
        return status;

    out->record_a_count = record_a_count;
    status = skip_array(size, cursor, record_a_count, 12u,
                        &out->record_a_offset, NULL);
    if (status != SGX544_USP_OK)
        return status;

    out->record_b_count = record_b_count;
    status = skip_array(size, cursor, record_b_count, 12u,
                        &out->record_b_offset, NULL);
    if (status != SGX544_USP_OK)
        return status;

    out->record_c_count = record_c_count;
    status = skip_array(size, cursor, record_c_count, 12u,
                        &out->record_c_offset, NULL);
    if (status != SGX544_USP_OK)
        return status;

    out->short_record_count = short_record_count;
    status = skip_array(size, cursor, short_record_count, 6u,
                        &out->short_records_offset, NULL);
    if (status != SGX544_USP_OK)
        return status;

    /* The consumer reads this bitmap only when the first raw dword is 1. */
    out->optional_bitmap_bits = bitmap_a_bits;
    out->optional_bitmap_present = first_word == 1u;
    status = skip_array(size, cursor,
                        out->optional_bitmap_present
                            ? bitmap_word_count(bitmap_a_bits) : 0u,
                        4u, &out->optional_bitmap_offset,
                        &out->optional_bitmap_bytes);
    if (status != SGX544_USP_OK)
        return status;

    out->bitmap_bits = bitmap_bits;
    status = skip_array(size, cursor, bitmap_word_count(bitmap_bits), 4u,
                        &out->bitmap_offset, &out->bitmap_bytes);
    if (status != SGX544_USP_OK)
        return status;

    out->pair_count = pair_count;
    return skip_array(size, cursor, pair_count, 4u, &out->pairs_offset, NULL);
}

enum sgx544_usp_status
sgx544_usp_parse_container(const uint8_t *bytes, size_t size,
                           struct sgx544_usp_view *out)
{
    uint32_t declared_bytes;
    size_t cursor = SGX544_USP_PREFIX_BYTES;
    bool saw_type1 = false;
    bool saw_opaque_payload = false;

    if (bytes == NULL || out == NULL)
        return SGX544_USP_INVALID_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (size < SGX544_USP_PREFIX_BYTES + 4u)
        return SGX544_USP_TRUNCATED;
    if (sgx544_read_le32(bytes) != SGX544_USP_MAGIC_P5200)
        return SGX544_USP_BAD_MAGIC;
    if (sgx544_read_le32(bytes + 4u) != SGX544_USP_VERSION_OBSERVED)
        return SGX544_USP_UNSUPPORTED_VERSION;

    declared_bytes = sgx544_read_le32(bytes + 8u);
    if (declared_bytes != size - SGX544_USP_PREFIX_BYTES)
        return SGX544_USP_BAD_SIZE;

    for (;;) {
        uint32_t tag;
        enum sgx544_usp_status status = SGX544_USP_OK;

        if (cursor > size || size - cursor < 4u)
            return SGX544_USP_TRUNCATED;
        tag = sgx544_read_le32(bytes + cursor);
        if (out->record_count == 0u && tag != 1u)
            return SGX544_USP_BAD_RECORD;
        if (tag == 0u || tag > 8u)
            return SGX544_USP_BAD_RECORD;

        out->record_count++;
        out->tag_counts[tag]++;
        cursor += 4u;

        switch (tag) {
        case 1:
            if (saw_type1)
                return SGX544_USP_BAD_RECORD;
            saw_type1 = true;
            status = parse_type1(bytes, size, &cursor, out);
            break;
        case 2: {
            uint16_t count;

            if (cursor > size || size - cursor < 2u)
                return SGX544_USP_TRUNCATED;
            count = read_le16(bytes + cursor);
            cursor += 2u;
            /* The reader consumes an 18-byte raw descriptor, then count
             * halfwords and count pairs of 32-bit values. */
            status = skip_array(size, &cursor, 18u, 1u, NULL, NULL);
            if (status == SGX544_USP_OK)
                status = skip_array(size, &cursor, count, 2u, NULL, NULL);
            if (status == SGX544_USP_OK)
                status = skip_array(size, &cursor, count, 8u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        }
        case 3:
            status = skip_array(size, &cursor, 10u, 1u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        case 4:
            status = skip_array(size, &cursor, 2u, 1u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        case 5:
            /* 1 halfword + 18 descriptor bytes + 1 dword + 12 halfwords
             * + either two dwords or four halfwords (same extent). */
            status = skip_array(size, &cursor, 56u, 1u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        case 6:
            /* 18 descriptor bytes + 1 dword + 26 halfwords. */
            status = skip_array(size, &cursor, 74u, 1u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        case 7:
            /* 20 dwords and one halfword. */
            status = skip_array(size, &cursor, 82u, 1u, NULL, NULL);
            saw_opaque_payload = true;
            break;
        case 8:
            if (!saw_type1)
                return SGX544_USP_BAD_RECORD;
            if (cursor != size)
                return SGX544_USP_BAD_SIZE;
            out->complete = true;
            out->terminal_tag_offset = cursor - 4u;
            return saw_opaque_payload ? SGX544_USP_PARTIAL : SGX544_USP_OK;
        default:
            return SGX544_USP_BAD_RECORD;
        }
        if (status != SGX544_USP_OK)
            return status;
    }
}

const char *
sgx544_usp_status_string(enum sgx544_usp_status status)
{
    switch (status) {
    case SGX544_USP_OK: return "container framing parsed";
    case SGX544_USP_PARTIAL:
        return "container framing parsed; payload semantics remain opaque";
    case SGX544_USP_INVALID_ARGUMENT: return "invalid argument";
    case SGX544_USP_TRUNCATED: return "truncated input";
    case SGX544_USP_BAD_MAGIC: return "unrecognized canonical magic";
    case SGX544_USP_UNSUPPORTED_VERSION: return "unsupported version";
    case SGX544_USP_BAD_SIZE: return "inconsistent declared size";
    case SGX544_USP_BAD_RECORD: return "invalid or unsupported record tag";
    }
    return "unknown USP parser status";
}
