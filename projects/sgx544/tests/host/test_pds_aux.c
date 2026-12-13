// SPDX-License-Identifier: MIT
#include "sgx544/pds_aux.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void
test_word_patterns(void)
{
    static const struct {
        enum sgx544_pds_aux_pattern pattern;
        uint8_t slot_a;
        uint8_t slot_b;
        uint32_t word;
    } vectors[] = {
        {SGX544_PDS_AUX_PATTERN_7018113, 0, 0, 0x07018113u},
        {SGX544_PDS_AUX_PATTERN_7018113, 2, 0, 0x07058113u},
        {SGX544_PDS_AUX_PATTERN_7600BB3, 4, 0, 0x07602bb3u},
        {SGX544_PDS_AUX_PATTERN_7800006, 6, 0, 0x07803226u},
        {SGX544_PDS_AUX_PATTERN_7000105, 8, 10, 0x071051a5u},
        {SGX544_PDS_AUX_PATTERN_TERMINATOR, 0, 0, 0xaf000000u}
    };

    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) {
        struct sgx544_pds_aux_pattern_fields fields;
        uint32_t word = 0;
        assert(sgx544_pds_aux_encode_pattern(vectors[i].pattern,
                                              vectors[i].slot_a,
                                              vectors[i].slot_b,
                                              &word) == SGX544_OK);
        assert(word == vectors[i].word);
        assert(sgx544_pds_aux_decode_pattern(word, &fields) == SGX544_OK);
        assert(fields.pattern == vectors[i].pattern);
        assert(fields.slot_a == vectors[i].slot_a);
        assert(fields.slot_b == vectors[i].slot_b);
    }

    for (uint8_t slot_a = 0; slot_a <= 46; slot_a += 2) {
        for (uint8_t slot_b = 0; slot_b <= 46; slot_b += 2) {
            for (int pattern = SGX544_PDS_AUX_PATTERN_7018113;
                 pattern <= SGX544_PDS_AUX_PATTERN_7800006; ++pattern) {
                struct sgx544_pds_aux_pattern_fields fields;
                uint32_t word;
                assert(sgx544_pds_aux_encode_pattern(
                           (enum sgx544_pds_aux_pattern)pattern,
                           slot_a, 0, &word) == SGX544_OK);
                assert(sgx544_pds_aux_decode_pattern(word, &fields) ==
                       SGX544_OK);
                assert(fields.pattern ==
                       (enum sgx544_pds_aux_pattern)pattern);
                assert(fields.slot_a == slot_a);
            }
            struct sgx544_pds_aux_pattern_fields fields;
            uint32_t word;
            assert(sgx544_pds_aux_encode_pattern(
                       SGX544_PDS_AUX_PATTERN_7000105, slot_a, slot_b,
                       &word) == SGX544_OK);
            assert(sgx544_pds_aux_decode_pattern(word, &fields) ==
                   SGX544_OK);
            assert(fields.pattern == SGX544_PDS_AUX_PATTERN_7000105);
            assert(fields.slot_a == slot_a && fields.slot_b == slot_b);
        }
    }

    struct sgx544_pds_aux_pattern_fields fields;
    uint32_t word = 0xdeadbeefu;
    assert(sgx544_pds_aux_decode_pattern(word, &fields) ==
           SGX544_UNKNOWN_ENCODING);
    assert(sgx544_pds_aux_encode_pattern(
               SGX544_PDS_AUX_PATTERN_7018113, 3, 0, &word) ==
           SGX544_INVALID_LAYOUT);
    assert(sgx544_pds_aux_encode_pattern(
               SGX544_PDS_AUX_PATTERN_7000105, 0, 48, &word) ==
           SGX544_INVALID_LAYOUT);
    assert(sgx544_pds_aux_encode_pattern(
               (enum sgx544_pds_aux_pattern)99, 0, 0, &word) ==
           SGX544_UNKNOWN_ENCODING);
    assert(sgx544_pds_aux_encode_pattern(
               SGX544_PDS_AUX_PATTERN_7018113, 0, 0, NULL) ==
           SGX544_INVALID_ARGUMENT);
}

static uint32_t
reference_span(uint32_t count, uint32_t output_offset)
{
    if (count == 0)
        return 0;
    --count;
    return output_offset + (count >> 1) * 4u + (count & 1u) + 1u;
}

static void
test_branch_matrix(void)
{
    _Alignas(16) uint8_t output[512];

    for (uint32_t pairs = 0; pairs <= 3; ++pairs) {
        for (uint32_t flags = 0; flags <= 3; ++flags) {
            for (uint32_t extra = 0; extra <= 1; ++extra) {
                struct sgx544_pds_aux_descriptor descriptor = {{0}};
                struct sgx544_pds_aux_result result;
                size_t expected_code_count;
                uint32_t count2, count1, span;
                descriptor.words[2] = pairs;
                for (uint32_t i = 3; i < SGX544_PDS_AUX_DESCRIPTOR_WORDS; ++i)
                    descriptor.words[i] = 0x100u + i * 3u;
                descriptor.words[9] = flags & 1u;
                descriptor.words[10] = (flags >> 1) & 1u;
                descriptor.words[11] = extra;
                memset(output, 0x6d, sizeof(output));
                assert(sgx544_pds_aux_emit(&descriptor, output,
                                           sizeof(output), &result) ==
                       SGX544_OK);

                count2 = pairs * 2u + (flags != 0u ? 2u : 0u);
                count1 = extra + (flags != 0u ? 1u : 0u);
                span = reference_span(count2, 0);
                uint32_t other = reference_span(count1, 2);
                if (other > span)
                    span = other;
                expected_code_count = pairs + (flags != 0u) + extra + 1u;
                if (result.data_span_dwords != span) {
                    fprintf(stderr,
                            "span mismatch pairs=%u flags=%u extra=%u class2=%u class1=%u got=%u expected=%u\n",
                            pairs, flags, extra, count2, count1,
                            result.data_span_dwords, span);
                    assert(result.data_span_dwords == span);
                }
                assert(result.code_offset_bytes == ((size_t)span * 4u + 15u) / 16u * 16u);
                assert(result.code_word_count == expected_code_count);
                assert(result.data_write_count == pairs * 2u +
                       (flags != 0u ? 3u : 0u) + extra);
                for (size_t i = 0; i < result.data_write_count; ++i)
                    assert((size_t)result.data_writes[i].dword_offset * 4u + 4u <=
                           result.code_offset_bytes);
                for (size_t i = 0; i + 1 < result.code_word_count; ++i) {
                    struct sgx544_pds_aux_pattern_fields fields;
                    assert(sgx544_pds_aux_decode_pattern(result.code_words[i],
                                                         &fields) == SGX544_OK);
                }
                assert(result.code_words[result.code_word_count - 1] ==
                       0xaf000000u);
            }
        }
    }
}

static void
test_emitter_known_formula(void)
{
    struct sgx544_pds_aux_descriptor descriptor = {{0}};
    struct sgx544_pds_aux_result result;
    _Alignas(16) uint8_t output[128];
    uint8_t before[128];

    descriptor.words[2] = 3;
    descriptor.words[3] = 0x11;
    descriptor.words[4] = 0x22;
    descriptor.words[5] = 0x33;
    descriptor.words[6] = 0x44;
    descriptor.words[7] = 0x55;
    descriptor.words[8] = 0x66;
    descriptor.words[9] = 1;
    descriptor.words[11] = 1;
    descriptor.words[12] = 0x55;
    descriptor.words[13] = 0x77;
    descriptor.words[14] = 0x88;
    descriptor.words[15] = 0x99;
    memset(output, 0xcd, sizeof(output));
    memcpy(before, output, sizeof(output));

    assert(sgx544_pds_aux_emit(&descriptor, output, sizeof(output), &result) ==
           SGX544_OK);
    assert(result.data_span_dwords == 14);
    assert(result.code_offset_bytes == 64);
    assert(result.total_bytes == 88);
    assert(result.data_write_count == 10);
    assert(result.code_word_count == 6);

    static const struct {
        uint16_t index;
        uint32_t value;
    } data[] = {
        {0, 0x11}, {1, 0x22}, {4, 0x33}, {5, 0x44},
        {10, 0x55}, {11, 0x66}, {2, 0x5500},
        {12, 0x77}, {13, 0x88}, {3, 0x99}
    };
    for (size_t i = 0; i < sizeof(data) / sizeof(data[0]); ++i) {
        assert(result.data_writes[i].dword_offset == data[i].index);
        assert(result.data_writes[i].value == data[i].value);
        assert(sgx544_read_le32(output + data[i].index * 4u) == data[i].value);
    }
    /* Slots not written by the source routine must remain untouched. */
    assert(!memcmp(output + 7u * 4u, before + 7u * 4u, 4));
    assert(!memcmp(output + 14u * 4u, before + 14u * 4u, 4));
    assert(!memcmp(output + 15u * 4u, before + 15u * 4u, 4));

    static const uint32_t code[] = {
        0x07018113u, 0x07058113u, 0x07602bb3u,
        0x07803226u, 0x071051a5u, 0xaf000000u
    };
    for (size_t i = 0; i < sizeof(code) / sizeof(code[0]); ++i) {
        assert(result.code_words[i] == code[i]);
        assert(sgx544_read_le32(output + result.code_offset_bytes + i * 4u) ==
               code[i]);
    }
}

static void
test_bounds_and_empty_descriptor(void)
{
    struct sgx544_pds_aux_descriptor descriptor = {{0}};
    struct sgx544_pds_aux_result result;
    _Alignas(16) uint8_t output[64];
    uint8_t before[64];
    memset(output, 0xa5, sizeof(output));
    memcpy(before, output, sizeof(output));
    memset(&result, 0x5a, sizeof(result));

    assert(sgx544_pds_aux_emit(&descriptor, output, sizeof(output), &result) ==
           SGX544_OK);
    assert(result.data_span_dwords == 0);
    assert(result.code_offset_bytes == 0);
    assert(result.total_bytes == 4);
    assert(result.code_word_count == 1);
    assert(result.code_words[0] == 0xaf000000u);
    assert(sgx544_read_le32(output) == 0xaf000000u);
    assert(!memcmp(output + 4, before + 4, sizeof(output) - 4));

    descriptor.words[2] = 4;
    memcpy(output, before, sizeof(output));
    assert(sgx544_pds_aux_emit(&descriptor, output, sizeof(output), &result) ==
           SGX544_INVALID_COUNT);
    assert(!memcmp(output, before, sizeof(output)));

    descriptor.words[2] = 0;
    assert(sgx544_pds_aux_emit(&descriptor, output, 3, &result) ==
           SGX544_OUTPUT_TOO_SMALL);
    assert(!memcmp(output, before, sizeof(output)));
    assert(sgx544_pds_aux_emit(&descriptor, output + 1, sizeof(output) - 1,
                               &result) == SGX544_INVALID_LAYOUT);
    assert(!memcmp(output, before, sizeof(output)));
    assert(sgx544_pds_aux_emit(NULL, output, sizeof(output), &result) ==
           SGX544_INVALID_ARGUMENT);
}

int
main(void)
{
    test_word_patterns();
    test_emitter_known_formula();
    test_branch_matrix();
    test_bounds_and_empty_descriptor();
    return 0;
}
