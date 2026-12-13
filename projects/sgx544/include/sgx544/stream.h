#ifndef SGX544_STREAM_H
#define SGX544_STREAM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_CCB_RECORD_BYTES 0x20u
#define SGX544_CCB_WORD_COUNT 8u
#define SGX544_CCB_RING_CAPACITY_OBSERVED 256u
#define SGX544_KICK_LIST_A_MAX 32u
#define SGX544_KICK_LIST_B_MAX 4u
#define SGX544_KICK_LIST_RECORD_BYTES 12u
#define SGX544_STAGE_LIST_RECORD_BYTES 8u
#define SGX544_KICK_LIST_A_OFFSET 0x38u
#define SGX544_KICK_LIST_B_OFFSET 0x1b8u
#define SGX544_STAGE_LIST_A_OFFSET 0x348u
#define SGX544_STAGE_LIST_B_OFFSET 0x448u
#define SGX544_STAGE_BYTES 0x468u

/* SGXMKIF cache-control flags from the public SGX544 interface, cross-checked
 * against the values accumulated by the P5200 kernel. */
enum sgx544_ccb_cache_control_flag {
    SGX544_CCB_CACHE_INVALIDATE_BIF_PAGE_TABLE = 0x1u,
    SGX544_CCB_CACHE_INVALIDATE_BIF_PAGE_DIRECTORY = 0x2u,
    SGX544_CCB_CACHE_INVALIDATE_BIF_SEGMENT_LIST = 0x4u,
    SGX544_CCB_CACHE_INVALIDATE_DATA = 0x8u
};

enum sgx544_status {
    SGX544_OK = 0,
    SGX544_INVALID_ARGUMENT,
    SGX544_TRUNCATED,
    SGX544_INVALID_COUNT,
    SGX544_OUTPUT_TOO_SMALL,
    SGX544_INVALID_TEXT,
    SGX544_INVALID_LAYOUT,
    SGX544_IO_ERROR,
    SGX544_UNKNOWN_ENCODING
};

struct sgx544_ccb_record {
    uint32_t words[SGX544_CCB_WORD_COUNT];
};

/* Field-name view from the public SGX544 SGXMKIF_COMMAND layout. The raw
 * record remains authoritative; data[] words are not otherwise decoded. */
struct sgx544_ccb_command_view {
    uint32_t service_address;
    uint32_t cache_control;
    uint32_t data[6];
};

struct sgx544_kick_record {
    uint32_t words[3];
};

struct sgx544_kick_lists {
    uint32_t count_a;
    uint32_t count_b;
    struct sgx544_kick_record list_a[SGX544_KICK_LIST_A_MAX];
    struct sgx544_kick_record list_b[SGX544_KICK_LIST_B_MAX];
};

struct sgx544_stage_pair {
    uint32_t words[2];
};

struct sgx544_staging_block {
    uint32_t count_a;
    uint32_t count_b;
    struct sgx544_stage_pair list_a[SGX544_KICK_LIST_A_MAX];
    struct sgx544_stage_pair list_b[SGX544_KICK_LIST_B_MAX];
};

uint32_t sgx544_read_le32(const uint8_t *p);
void sgx544_write_le32(uint8_t *p, uint32_t value);

/* Parses consecutive 32-byte CCB records. Words remain raw: command payload
 * meanings are not established by the available SGX544 evidence. */
enum sgx544_status sgx544_parse_ccb_records(
    const uint8_t *bytes, size_t size,
    struct sgx544_ccb_record *records, size_t record_capacity,
    size_t *record_count);

/* Names the first two words using the public SGX544 CCB interface and keeps
 * the remaining six words raw. See docs/CCB-STRUCTURE.md for provenance. */
enum sgx544_status sgx544_ccb_record_view(
    const struct sgx544_ccb_record *record,
    struct sgx544_ccb_command_view *out);

/* Parses only the two three-dword arrays in the observed SGXKickTA payload. */
enum sgx544_status sgx544_parse_kick_lists(
    const uint8_t *bytes, size_t size, struct sgx544_kick_lists *out);

/* Parses count and address/tag pairs in the kernel staging block. */
enum sgx544_status sgx544_parse_staging_block(
    const uint8_t *bytes, size_t size, struct sgx544_staging_block *out);

/* A byte-preserving assembly notation, not a USSE2 or PDS instruction codec.
 * The current notation is one or more `.byte 0xNN` directives per line. */
enum sgx544_status sgx544_disassemble_bytes(
    const uint8_t *bytes, size_t size, FILE *out);
enum sgx544_status sgx544_assemble_bytes(
    FILE *in, uint8_t *out, size_t capacity, size_t *written);

const char *sgx544_status_string(enum sgx544_status status);

#ifdef __cplusplus
}
#endif

#endif
