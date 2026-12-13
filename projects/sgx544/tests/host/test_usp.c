/* SPDX-License-Identifier: MIT */
#include "sgx544/stream.h"
#include "sgx544/usp.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

#define TYPE1_BASE_BYTES (SGX544_USP_PREFIX_BYTES + 4u + \
                          SGX544_USP_TAG1_FIXED_BYTES)

static void
write_le16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void
initialize_packet(uint8_t *packet, size_t size)
{
    memset(packet, 0, size);
    sgx544_write_le32(packet, SGX544_USP_MAGIC_P5200);
    sgx544_write_le32(packet + 4u, SGX544_USP_VERSION_OBSERVED);
    sgx544_write_le32(packet + 8u,
                      (uint32_t)(size - SGX544_USP_PREFIX_BYTES));
    sgx544_write_le32(packet + SGX544_USP_PREFIX_BYTES, 1u);
}

static void
test_minimal_complete_container(void)
{
    uint8_t packet[TYPE1_BASE_BYTES + 4u];
    struct sgx544_usp_view view;

    initialize_packet(packet, sizeof(packet));
    sgx544_write_le32(packet + sizeof(packet) - 4u, 8u);
    assert(sgx544_usp_parse_container(packet, sizeof(packet), &view) ==
           SGX544_USP_OK);
    assert(view.complete);
    assert(view.record_count == 2u);
    assert(view.tag_counts[1] == 1u && view.tag_counts[8] == 1u);
    assert(view.terminal_tag_offset == sizeof(packet) - 4u);
    assert(view.word_array_count == 0u);
    assert(view.record_a_count == 0u && view.record_b_count == 0u);
    assert(view.record_c_count == 0u && view.short_record_count == 0u);
}

static void
test_counted_type1_regions(void)
{
    uint8_t packet[210];
    const size_t fixed = 16u;
    struct sgx544_usp_view view;

    initialize_packet(packet, sizeof(packet));
    sgx544_write_le32(packet + fixed, 1u);
    sgx544_write_le32(packet + fixed + 24u, 2u);
    write_le16(packet + fixed + 62u, 1u);
    write_le16(packet + fixed + 64u, 1u);
    sgx544_write_le32(packet + fixed + 66u, 1u);
    write_le16(packet + fixed + 70u, 1u);
    write_le16(packet + fixed + 114u, 33u);
    write_le16(packet + fixed + 116u, 2u);
    write_le16(packet + fixed + 118u, 1u);
    sgx544_write_le32(packet + sizeof(packet) - 4u, 8u);

    assert(sgx544_usp_parse_container(packet, sizeof(packet), &view) ==
           SGX544_USP_OK);
    assert(view.complete);
    assert(view.word_array_count == 2u);
    assert(view.word_array_offset == 140u);
    assert(view.record_a_count == 1u && view.record_a_offset == 148u);
    assert(view.record_b_count == 1u && view.record_b_offset == 160u);
    assert(view.record_c_count == 1u && view.record_c_offset == 172u);
    assert(view.short_record_count == 1u && view.short_records_offset == 184u);
    assert(view.optional_bitmap_present && view.optional_bitmap_bits == 33u);
    assert(view.optional_bitmap_offset == 190u &&
           view.optional_bitmap_bytes == 8u);
    assert(view.bitmap_bits == 2u && view.bitmap_offset == 198u &&
           view.bitmap_bytes == 4u);
    assert(view.pair_count == 1u && view.pairs_offset == 202u);
    assert(view.terminal_tag_offset == 206u);
}

static void
test_opaque_record_framing(void)
{
    static const size_t payload_sizes[] = {
        0u, 0u, 30u, 10u, 2u, 56u, 74u, 82u
    };
    uint8_t packet[256];

    for (uint32_t tag = 2u; tag <= 7u; ++tag) {
        struct sgx544_usp_view view;
        size_t tag_offset = TYPE1_BASE_BYTES;
        size_t terminal_offset = tag_offset + 4u + payload_sizes[tag];
        size_t packet_size = terminal_offset + 4u;

        initialize_packet(packet, packet_size);
        sgx544_write_le32(packet + tag_offset, tag);
        if (tag == 2u)
            write_le16(packet + tag_offset + 4u, 1u);
        sgx544_write_le32(packet + terminal_offset, 8u);

        assert(sgx544_usp_parse_container(packet, packet_size, &view) ==
               SGX544_USP_PARTIAL);
        assert(view.complete);
        assert(view.record_count == 3u);
        assert(view.tag_counts[1] == 1u);
        assert(view.tag_counts[tag] == 1u);
        assert(view.tag_counts[8] == 1u);
        assert(view.terminal_tag_offset == terminal_offset);
    }
}

static void
test_rejections_and_truncation(void)
{
    const size_t base_size = TYPE1_BASE_BYTES + 4u;
    uint8_t packet[TYPE1_BASE_BYTES + 5u];
    struct sgx544_usp_view view;

    initialize_packet(packet, base_size);
    sgx544_write_le32(packet + base_size - 4u, 8u);
    packet[0] ^= 1u;
    assert(sgx544_usp_parse_container(packet, base_size, &view) ==
           SGX544_USP_BAD_MAGIC);

    initialize_packet(packet, base_size);
    sgx544_write_le32(packet + 4u, 0x26u);
    assert(sgx544_usp_parse_container(packet, base_size, &view) ==
           SGX544_USP_UNSUPPORTED_VERSION);

    initialize_packet(packet, base_size);
    sgx544_write_le32(packet + SGX544_USP_PREFIX_BYTES, 2u);
    assert(sgx544_usp_parse_container(packet, base_size, &view) ==
           SGX544_USP_BAD_RECORD);

    initialize_packet(packet, base_size);
    sgx544_write_le32(packet + 8u,
                      (uint32_t)(base_size - SGX544_USP_PREFIX_BYTES - 1u));
    assert(sgx544_usp_parse_container(packet, base_size, &view) ==
           SGX544_USP_BAD_SIZE);

    initialize_packet(packet, base_size - 1u);
    assert(sgx544_usp_parse_container(packet, base_size - 1u, &view) ==
           SGX544_USP_TRUNCATED);

    initialize_packet(packet, base_size);
    sgx544_write_le32(packet + 40u, 1u);
    sgx544_write_le32(packet + base_size - 4u, 8u);
    assert(sgx544_usp_parse_container(packet, base_size, &view) ==
           SGX544_USP_TRUNCATED);

    initialize_packet(packet, base_size + 1u);
    sgx544_write_le32(packet + base_size - 4u, 8u);
    assert(sgx544_usp_parse_container(packet, base_size + 1u, &view) ==
           SGX544_USP_BAD_SIZE);
    assert(sgx544_usp_parse_container(NULL, 0u, &view) ==
           SGX544_USP_INVALID_ARGUMENT);
    assert(sgx544_usp_parse_container(packet, base_size, NULL) ==
           SGX544_USP_INVALID_ARGUMENT);
}

int
main(void)
{
    test_minimal_complete_container();
    test_counted_type1_regions();
    test_opaque_record_framing();
    test_rejections_and_truncation();
    return 0;
}
