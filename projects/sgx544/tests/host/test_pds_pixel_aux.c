// SPDX-License-Identifier: MIT
#include "sgx544/pds_pixel_aux.h"

#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint32_t
read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void
test_word_vectors(void)
{
    static const struct {
        uint8_t mode;
        uint8_t slot;
        uint32_t field_a;
        uint32_t field_b;
        uint32_t expected;
    } vectors[] = {
        {5, 0, 0, 0, 0x070001b5u},
        {2, 0, 0, 0, 0x07000102u},
        {2, 1, 1, 2, 0x07000662u},
        {2, 2, 3, 4, 0x07040bc2u},
        {2, 3, 5, 6, 0x07040d62u},
        {2, 4, 7, 8, 0x070411c2u},
        {4, 0, 0, 0, 0x07000004u},
        {4, 1, 1, 2, 0x07000064u},
        {4, 2, 0, 3, 0x07040834u},
        {4, 3, 1, 4, 0x07040844u},
        {4, 4, 0, 5, 0x07041054u}
    };

    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) {
        uint32_t word = 0;
        assert(sgx544_pds_pixel_aux_encode_word(
                   vectors[i].mode, vectors[i].slot,
                   vectors[i].field_a, vectors[i].field_b, &word) ==
               SGX544_OK);
        if (word != vectors[i].expected) {
            fprintf(stderr,
                    "word vector %zu: mode=%u slot=%u got=0x%08" PRIx32
                    " expected=0x%08" PRIx32 "\n",
                    i, vectors[i].mode, vectors[i].slot, word,
                    vectors[i].expected);
            assert(word == vectors[i].expected);
        }
    }
    {
        uint32_t word = 0;
        assert(sgx544_pds_pixel_aux_encode_word(3, 0, 0, 0, &word) ==
               SGX544_UNKNOWN_ENCODING);
        assert(sgx544_pds_pixel_aux_encode_word(5, 1, 0, 0, &word) ==
               SGX544_UNKNOWN_ENCODING);
        assert(sgx544_pds_pixel_aux_encode_word(2, 96, 0, 0, &word) ==
               SGX544_INVALID_LAYOUT);
    }
}

static void
test_vector_table_transform(void)
{
    const uint32_t constants[8u * 4u] = {
        0x01010101u, 0x02020202u, 0x03030303u, 0x04040404u,
        0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u,
        0xaaaaaaaau, 0xbbbbbbbbu, 0xccccccccu, 0xddddddddu,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0x0f0f0f0fu, 0xf0f0f0f0u, 0x00ff00ffu, 0xff00ff00u,
        0, 0, 0, 0
    };
    const struct sgx544_pds_pixel_aux_vector_record records[2] = {
        {
            .index_0 = 0,
            .index_1 = 0,
            .base_words = {0x80000000u, 0, 0x00000003u, 0x10000000u},
            .mask_words = {0xffffffffu, 0x00ffffffu, 0xff000000u, 0}
        },
        {
            .index_0 = 1,
            .index_1 = 2,
            .base_words = {1, 2, 3, 4},
            .mask_words = {0x0f0f0f0fu, 0xffffffffu,
                           0x00ff00ffu, 0xff00ff00u}
        }
    };
    uint32_t output[8] = {0};
    size_t written = 99;

    assert(sgx544_pds_pixel_aux_build_vector_table(
               records, 2, constants, 8, output, 2, &written) == SGX544_OK);
    assert(written == 2);
    assert(output[0] == 0x81010101u);
    assert(output[1] == 0x00020202u);
    assert(output[2] == 0x03000003u);
    assert(output[3] == 0x10000000u);
    assert(output[4] == 0x0f0f0f0fu);
    assert(output[5] == 0xf0f0f0f2u);
    assert(output[6] == 0x00ff00ffu);
    assert(output[7] == 0xff00ff04u);
}

static void
test_vector_table_rejects_bad_index_without_writes(void)
{
    const struct sgx544_pds_pixel_aux_vector_record records[2] = {
        {.index_0 = 0, .index_1 = 0,
         .base_words = {1, 2, 3, 4}, .mask_words = {0, 0, 0, 0}},
        {.index_0 = 0, .index_1 = 7,
         .base_words = {5, 6, 7, 8}, .mask_words = {0, 0, 0, 0}}
    };
    const uint32_t constants[4] = {10, 11, 12, 13};
    uint32_t output[8];
    uint32_t before[8];
    size_t written = 55;

    for (size_t i = 0; i < 8; ++i)
        output[i] = before[i] = 0xdead0000u + (uint32_t)i;
    assert(sgx544_pds_pixel_aux_build_vector_table(
               records, 2, constants, 1, output, 2, &written) ==
           SGX544_INVALID_COUNT);
    assert(memcmp(output, before, sizeof(output)) == 0);
    assert(written == 55);
}

static void
test_empty_descriptor_preserves_data_holes(void)
{
    struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {0x11111111u, 0x22222222u, 0x33333333u},
        .entries = NULL,
        .entry_count = 0,
        .vector_words = NULL,
        .vector_count = 0
    };
    struct sgx544_pds_pixel_aux_result result;
    _Alignas(16) uint8_t output[2048];

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_OK);
    assert(result.data_span_dwords == 3);
    assert(result.code_offset_bytes == 16);
    assert(result.total_bytes == 24);
    assert(result.data_write_count == 3);
    assert(result.code_word_count == 2);
    assert(read_le32(output + 0) == 0x11111111u);
    assert(read_le32(output + 4) == 0x22222222u);
    assert(read_le32(output + 8) == 0x33333333u);
    assert(read_le32(output + 12) == 0xa5a5a5a5u);
    assert(read_le32(output + 16) == 0x070001b5u);
    assert(read_le32(output + 20) == 0xaf000000u);
    assert(result.code_word_kinds[0] == SGX544_PDS_PIXEL_AUX_WORD_MODE_5);
    assert(result.code_word_kinds[1] == SGX544_PDS_PIXEL_AUX_WORD_TERMINATOR);
}

static void
test_alignment_gap_is_preserved(void)
{
    const struct sgx544_pds_pixel_aux_entry entries[2] = {
        {
            .data_word = 0x11111111u,
            .vector_index = SGX544_PDS_PIXEL_AUX_NO_VECTOR,
            .word_0x518 = 0,
            .byte_0x418 = 0,
            .byte_0x498 = 0
        },
        {
            .data_word = 0x22222222u,
            .vector_index = SGX544_PDS_PIXEL_AUX_NO_VECTOR,
            .word_0x518 = 0,
            .byte_0x418 = 0,
            .byte_0x498 = 0
        }
    };
    const struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {1, 2, 3},
        .entries = entries,
        .entry_count = 2,
        .vector_words = NULL,
        .vector_count = 0
    };
    struct sgx544_pds_pixel_aux_result result;
    _Alignas(16) uint8_t output[256];

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_OK);
    assert(result.data_span_dwords == 5);
    assert(result.code_offset_bytes == 32);
    assert(read_le32(output + 20) == 0xa5a5a5a5u);
    assert(read_le32(output + 24) == 0xa5a5a5a5u);
    assert(read_le32(output + 28) == 0xa5a5a5a5u);
}

static void
test_sentinel_entry(void)
{
    const struct sgx544_pds_pixel_aux_entry entry = {
        .data_word = 0xabcdef0fu,
        .vector_index = SGX544_PDS_PIXEL_AUX_NO_VECTOR,
        .word_0x518 = 0,
        .byte_0x418 = 0x35,
        .byte_0x498 = 0
    };
    const struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {1, 2, 3},
        .entries = &entry,
        .entry_count = 1,
        .vector_words = NULL,
        .vector_count = 0
    };
    struct sgx544_pds_pixel_aux_result result;
    _Alignas(16) uint8_t output[256];

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_OK);
    assert(result.data_span_dwords == 4);
    assert(result.code_offset_bytes == 16);
    assert(result.total_bytes == 28);
    assert(result.code_word_count == 3);
    assert(read_le32(output + 12) == entry.data_word);
    assert(read_le32(output + 16) == 0x070001b5u);
    assert(read_le32(output + 20) == 0x07040f52u);
    assert(read_le32(output + 24) == 0xaf000000u);
}

static void
test_vector_entry(void)
{
    const uint32_t vector_words[4] = {
        0xaaaa0001u, 0xbbbb0002u, 0xcccc0003u, 0xdddd0004u
    };
    const struct sgx544_pds_pixel_aux_entry entry = {
        .data_word = 0x12345678u,
        .vector_index = 0,
        .word_0x518 = 1,
        .byte_0x418 = 0x12,
        .byte_0x498 = 0x34
    };
    const struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {1, 2, 3},
        .entries = &entry,
        .entry_count = 1,
        .vector_words = vector_words,
        .vector_count = 1
    };
    struct sgx544_pds_pixel_aux_result result;
    _Alignas(16) uint8_t output[256];

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_OK);
    assert(result.data_span_dwords == 8);
    assert(result.code_offset_bytes == 32);
    assert(result.total_bytes == 48);
    assert(result.data_write_count == 8);
    for (size_t i = 0; i < 4; ++i)
        assert(read_le32(output + (4u + i) * 4u) == vector_words[i]);
    assert(read_le32(output + 12) == entry.data_word);
    assert(read_le32(output + 32) == 0x070001b5u);
    assert(read_le32(output + 36) == 0x07040da2u);
    assert(read_le32(output + 40) == 0x07041344u);
    assert(read_le32(output + 44) == 0xaf000000u);
}

static void
test_pending_merge(void)
{
    const uint32_t vector_words[4] = {10, 11, 12, 13};
    const struct sgx544_pds_pixel_aux_entry entries[2] = {
        {
            .data_word = 0x1234000fu,
            .vector_index = SGX544_PDS_PIXEL_AUX_NO_VECTOR,
            .word_0x518 = 0,
            .byte_0x418 = 0x21,
            .byte_0x498 = 0
        },
        {
            .data_word = 0xabcdef89u,
            .vector_index = 0,
            .word_0x518 = 1,
            .byte_0x418 = 0x56,
            .byte_0x498 = 0x34
        }
    };
    const struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {1, 2, 3},
        .entries = entries,
        .entry_count = 2,
        .vector_words = vector_words,
        .vector_count = 1
    };
    struct sgx544_pds_pixel_aux_result result;
    _Alignas(16) uint8_t output[256];

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_OK);
    assert(result.data_span_dwords == 8);
    assert(result.code_offset_bytes == 32);
    assert(result.data_write_count == 9);
    assert(read_le32(output + 12) == 0x12340f89u);
    assert(read_le32(output + 16) == 10u);
    assert(read_le32(output + 28) == 13u);
    assert(result.code_word_count == 4);
    assert(read_le32(output + 32) == 0x070001b5u);
    assert(read_le32(output + 36) == 0x07041f92u);
    assert(read_le32(output + 40) == 0x07041344u);
    assert(read_le32(output + 44) == 0xaf000000u);
}

static void
test_validation_is_non_mutating(void)
{
    struct sgx544_pds_pixel_aux_result result;
    struct sgx544_pds_pixel_aux_entry entry = {
        .data_word = 1,
        .vector_index = 2,
        .word_0x518 = 0,
        .byte_0x418 = 0,
        .byte_0x498 = 0
    };
    struct sgx544_pds_pixel_aux_descriptor descriptor = {
        .initial_words = {1, 2, 3},
        .entries = &entry,
        .entry_count = 1,
        .vector_words = NULL,
        .vector_count = 0
    };
    _Alignas(16) uint8_t output[256];
    uint8_t before[sizeof(output)];

    memset(output, 0x5a, sizeof(output));
    memcpy(before, output, sizeof(output));
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_INVALID_COUNT);
    assert(memcmp(output, before, sizeof(output)) == 0);

    entry.vector_index = SGX544_PDS_PIXEL_AUX_NO_VECTOR;
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, 8, &result) ==
           SGX544_OUTPUT_TOO_SMALL);
    assert(memcmp(output, before, sizeof(output)) == 0);

    assert(sgx544_pds_pixel_aux_emit(&descriptor, output + 1,
                                     sizeof(output) - 1u, &result) ==
           SGX544_INVALID_LAYOUT);
    assert(memcmp(output, before, sizeof(output)) == 0);

    descriptor.entry_count = SGX544_PDS_PIXEL_AUX_MAX_ENTRIES + 1u;
    assert(sgx544_pds_pixel_aux_emit(&descriptor, output, sizeof(output),
                                     &result) == SGX544_INVALID_COUNT);
    assert(memcmp(output, before, sizeof(output)) == 0);
}

int
main(void)
{
    test_word_vectors();
    test_vector_table_transform();
    test_vector_table_rejects_bad_index_without_writes();
    test_empty_descriptor_preserves_data_holes();
    test_alignment_gap_is_preserved();
    test_sentinel_entry();
    test_vector_entry();
    test_pending_merge();
    test_validation_is_non_mutating();
    return 0;
}
