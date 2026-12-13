/* SPDX-License-Identifier: MIT */
#ifndef SGX544_USP_H
#define SGX544_USP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_USP_MAGIC_P5200 UINT32_C(0x55535020)
#define SGX544_USP_VERSION_OBSERVED UINT32_C(0x25)
#define SGX544_USP_PREFIX_BYTES 12u
#define SGX544_USP_TAG1_FIXED_BYTES 124u

enum sgx544_usp_status {
    SGX544_USP_OK = 0,
    SGX544_USP_PARTIAL,
    SGX544_USP_INVALID_ARGUMENT,
    SGX544_USP_TRUNCATED,
    SGX544_USP_BAD_MAGIC,
    SGX544_USP_UNSUPPORTED_VERSION,
    SGX544_USP_BAD_SIZE,
    SGX544_USP_BAD_RECORD
};

/* Offsets/counts established from the rev. 115 consumer's type-1 parser.
 * The record payloads are retained in the caller's original byte buffer. */
struct sgx544_usp_view {
    uint32_t word_array_count;
    size_t word_array_offset;

    uint16_t record_a_count;
    size_t record_a_offset;
    uint32_t record_b_count;
    size_t record_b_offset;
    uint16_t record_c_count;
    size_t record_c_offset;
    uint16_t short_record_count;
    size_t short_records_offset;

    uint16_t optional_bitmap_bits;
    bool optional_bitmap_present;
    size_t optional_bitmap_offset;
    size_t optional_bitmap_bytes;

    uint16_t bitmap_bits;
    size_t bitmap_offset;
    size_t bitmap_bytes;

    uint16_t pair_count;
    size_t pairs_offset;
    size_t record_count;
    uint32_t tag_counts[9];
    size_t terminal_tag_offset;
    bool complete;
};

/* Parses the P5200-writer magic/version envelope, the rev. 115 consumer's
 * type-1 header/arrays, and record boundaries for tags 2..7. Their payloads
 * stay opaque; PARTIAL means framing is complete but those payload semantics
 * are not decoded. The input bytes are never modified. */
enum sgx544_usp_status sgx544_usp_parse_container(
    const uint8_t *bytes, size_t size, struct sgx544_usp_view *out);

const char *sgx544_usp_status_string(enum sgx544_usp_status status);

#ifdef __cplusplus
}
#endif

#endif
