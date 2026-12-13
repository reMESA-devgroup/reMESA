#include "sgx544/stream.h"

#include <string.h>

uint32_t
sgx544_read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void
sgx544_write_le32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

enum sgx544_status
sgx544_parse_ccb_records(const uint8_t *bytes, size_t size,
                         struct sgx544_ccb_record *records,
                         size_t record_capacity, size_t *record_count)
{
    size_t count;
    size_t i;
    size_t j;

    if (bytes == NULL || record_count == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (size % SGX544_CCB_RECORD_BYTES != 0)
        return SGX544_TRUNCATED;
    count = size / SGX544_CCB_RECORD_BYTES;
    if (count > SGX544_CCB_RING_CAPACITY_OBSERVED)
        return SGX544_INVALID_COUNT;
    if (count != 0 && (records == NULL || record_capacity < count))
        return SGX544_OUTPUT_TOO_SMALL;
    for (i = 0; i < count; ++i) {
        for (j = 0; j < SGX544_CCB_WORD_COUNT; ++j)
            records[i].words[j] = sgx544_read_le32(
                bytes + i * SGX544_CCB_RECORD_BYTES + j * 4u);
    }
    *record_count = count;
    return SGX544_OK;
}

enum sgx544_status
sgx544_ccb_record_view(const struct sgx544_ccb_record *record,
                       struct sgx544_ccb_command_view *out)
{
    size_t i;

    if (record == NULL || out == NULL)
        return SGX544_INVALID_ARGUMENT;
    out->service_address = record->words[0];
    out->cache_control = record->words[1];
    for (i = 0; i < 6u; ++i)
        out->data[i] = record->words[i + 2u];
    return SGX544_OK;
}

static enum sgx544_status
parse_counted_records(const uint8_t *bytes, size_t size, size_t count_offset,
                     size_t records_offset, uint32_t max_count,
                     uint32_t words_per_record, uint32_t *count_out,
                     struct sgx544_kick_record *records)
{
    uint32_t count;
    size_t end;
    size_t i;
    size_t j;

    if (count_offset > size || size - count_offset < 4u)
        return SGX544_TRUNCATED;
    count = sgx544_read_le32(bytes + count_offset);
    if (count > max_count)
        return SGX544_INVALID_COUNT;
    if (count != 0 &&
        ((size_t)count > (SIZE_MAX - records_offset) /
                             SGX544_KICK_LIST_RECORD_BYTES))
        return SGX544_INVALID_COUNT;
    end = records_offset +
          (size_t)count * SGX544_KICK_LIST_RECORD_BYTES;
    if (end > size)
        return SGX544_TRUNCATED;
    for (i = 0; i < count; ++i) {
        for (j = 0; j < words_per_record; ++j)
            records[i].words[j] = sgx544_read_le32(
                bytes + records_offset + i * SGX544_KICK_LIST_RECORD_BYTES +
                j * 4u);
    }
    *count_out = count;
    return SGX544_OK;
}

enum sgx544_status
sgx544_parse_kick_lists(const uint8_t *bytes, size_t size,
                        struct sgx544_kick_lists *out)
{
    enum sgx544_status status;

    if (bytes == NULL || out == NULL)
        return SGX544_INVALID_ARGUMENT;
    memset(out, 0, sizeof(*out));
    status = parse_counted_records(bytes, size, 0x30u,
                                   SGX544_KICK_LIST_A_OFFSET,
                                   SGX544_KICK_LIST_A_MAX, 3u,
                                   &out->count_a, out->list_a);
    if (status != SGX544_OK)
        return status;
    return parse_counted_records(bytes, size, 0x34u,
                                 SGX544_KICK_LIST_B_OFFSET,
                                 SGX544_KICK_LIST_B_MAX, 3u,
                                 &out->count_b, out->list_b);
}

static enum sgx544_status
parse_stage_list(const uint8_t *bytes, size_t size, size_t count_offset,
                 size_t list_offset, uint32_t max_count, uint32_t *count_out,
                 struct sgx544_stage_pair *pairs)
{
    uint32_t count;
    size_t end;
    size_t i;

    if (count_offset > size || size - count_offset < 4u)
        return SGX544_TRUNCATED;
    count = sgx544_read_le32(bytes + count_offset);
    if (count > max_count)
        return SGX544_INVALID_COUNT;
    end = list_offset + (size_t)count * SGX544_STAGE_LIST_RECORD_BYTES;
    if (end > size)
        return SGX544_TRUNCATED;
    for (i = 0; i < count; ++i) {
        pairs[i].words[0] = sgx544_read_le32(
            bytes + list_offset + i * SGX544_STAGE_LIST_RECORD_BYTES);
        pairs[i].words[1] = sgx544_read_le32(
            bytes + list_offset + i * SGX544_STAGE_LIST_RECORD_BYTES + 4u);
    }
    *count_out = count;
    return SGX544_OK;
}

enum sgx544_status
sgx544_parse_staging_block(const uint8_t *bytes, size_t size,
                           struct sgx544_staging_block *out)
{
    enum sgx544_status status;

    if (bytes == NULL || out == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (size < SGX544_STAGE_BYTES)
        return SGX544_TRUNCATED;
    memset(out, 0, sizeof(*out));
    status = parse_stage_list(bytes, size, 0x04u,
                              SGX544_STAGE_LIST_A_OFFSET,
                              SGX544_KICK_LIST_A_MAX, &out->count_a,
                              out->list_a);
    if (status != SGX544_OK)
        return status;
    return parse_stage_list(bytes, size, 0x08u,
                            SGX544_STAGE_LIST_B_OFFSET,
                            SGX544_KICK_LIST_B_MAX, &out->count_b,
                            out->list_b);
}

const char *
sgx544_status_string(enum sgx544_status status)
{
    switch (status) {
    case SGX544_OK: return "ok";
    case SGX544_INVALID_ARGUMENT: return "invalid argument";
    case SGX544_TRUNCATED: return "truncated input or incomplete record";
    case SGX544_INVALID_COUNT: return "count exceeds observed bounds";
    case SGX544_OUTPUT_TOO_SMALL: return "output buffer too small";
    case SGX544_IO_ERROR: return "stream I/O error";
    case SGX544_INVALID_LAYOUT: return "inconsistent capture layout";
    case SGX544_INVALID_TEXT: return "invalid assembly text";
    case SGX544_UNKNOWN_ENCODING: return "unknown instruction or emitter encoding";
    }
    return "unknown status";
}
