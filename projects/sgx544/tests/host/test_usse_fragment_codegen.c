// SPDX-License-Identifier: MIT
#include "sgx544/usse_fragment_codegen.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check_case(const struct sgx544_usse_fragment_codegen_args *args,
    const uint32_t *expected, size_t expected_count)
{
    uint32_t words[32];
    size_t written = 999;
    memset(words, 0xa5, sizeof(words));
    assert(sgx544_usse_fragment_codegen_emit(args, words, 32, &written) == SGX544_OK);
    assert(written == expected_count);
    for (size_t i = 0; i < expected_count; ++i) {
        if (words[i] != expected[i]) {
            fprintf(stderr, "word[%zu]: got 0x%08x expected 0x%08x\n",
                    i, words[i], expected[i]);
            assert(words[i] == expected[i]);
        }
    }
    for (size_t i = written; i < 32; ++i)
        assert(words[i] == UINT32_C(0xa5a5a5a5));
}

int main(void)
{
    static const uint32_t expected_base[22] = {
        0x00000004,0xfca00000,0x60203680,0x50a30008,
        0x60402880,0x50a30008,0x00000082,0xa8800400,
        0x60202900,0x50a30008,0x80000601,0xa8820400,
        0x00545678,0xfca04110,0x00200400,0xfca00000,
        0x00000082,0xa8800480,0x00200008,0xfca00040,
        0x20000084,0xf0a00802
    };
    const struct sgx544_usse_fragment_codegen_args base = {
        0x12345678,1,4,0,0,0,0
    };
    check_case(&base, expected_base, 22);
    struct sgx544_usse_fragment_codegen_args base_table_zero = base;
    base_table_zero.raw_table_selector = 0;
    uint32_t base_table_zero_expected[22];
    memcpy(base_table_zero_expected, expected_base, sizeof(base_table_zero_expected));
    base_table_zero_expected[20] = 0x00000084u;
    check_case(&base_table_zero, base_table_zero_expected, 22);

    static const uint32_t expected_extended[28] = {
        0x00400004,0xfca00000,0x60603680,0x50a30008,
        0x60802880,0x50a30008,0x00408184,0xa8800400,
        0x60602900,0x50a30008,0x80408603,0xa8820400,
        0x00800000,0xfca00000,0x00600400,0xfca00000,
        0x00408184,0xa8800480,0x00600008,0xfca00040,
        0x01000001,0xfa100000,0x10008184,0xf0a01802,
        0x01010101,0xfa100000,0x00000000,0xf8200000
    };
    const struct sgx544_usse_fragment_codegen_args extended = {
        0,2,4,2,1,0,1
    };
    check_case(&extended, expected_extended, 28);
    struct sgx544_usse_fragment_codegen_args extended_alternate = extended;
    extended_alternate.raw_pair_variant = 1;
    uint32_t extended_alternate_words[28];
    size_t extended_alternate_count = 0;
    assert(sgx544_usse_fragment_codegen_emit(&extended_alternate,
        extended_alternate_words, 28, &extended_alternate_count) == SGX544_OK);
    assert(extended_alternate_count == 24);
    assert(memcmp(extended_alternate_words, expected_extended,
                  20 * sizeof(uint32_t)) == 0);
    assert(extended_alternate_words[20] == 0x00808180u);
    assert(extended_alternate_words[21] == 0xe8a00832u);
    assert(extended_alternate_words[22] == 0 &&
           extended_alternate_words[23] == 0xf9200000u);

    static const uint32_t expected_alternate[24] = {
        0x00000004,0xfca00000,0x60203680,0x50a30008,
        0x60402880,0x50a30008,0x00000082,0xa8800400,
        0x60202900,0x50a30008,0x80000601,0xa8820400,
        0x00545678,0xfca04110,0x00200400,0xfca00000,
        0x00000082,0xa8800480,0x00200008,0xfca00040,
        0x00a00080,0xe8a00802,0x00000000,0xf9200000
    };
    const struct sgx544_usse_fragment_codegen_args alternate = {
        0x12345678,0,5,0,0,1,1
    };
    check_case(&alternate, expected_alternate, 24);
    struct sgx544_usse_fragment_codegen_args alternate_table_one = alternate;
    alternate_table_one.raw_table_selector = 1;
    uint32_t alternate_words[28];
    size_t alternate_count = 0;
    assert(sgx544_usse_fragment_codegen_emit(&alternate_table_one,
        alternate_words, 28, &alternate_count) == SGX544_OK);
    assert(alternate_count == 24);
    assert(memcmp(alternate_words, expected_alternate, 21 * sizeof(uint32_t)) == 0);
    assert(alternate_words[21] == 0xe8a00882u);
    assert(alternate_words[22] == 0 && alternate_words[23] == 0xf9200000u);

    uint32_t words[28];
    size_t written = 77;
    memset(words, 0x5a, sizeof(words));
    const uint32_t before[28] = {
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,
        0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a,0x5a5a5a5a
    };
    struct sgx544_usse_fragment_codegen_args bad = base;
    bad.raw_table_selector = 3;
    assert(sgx544_usse_fragment_codegen_emit(&bad, words, 28, &written) == SGX544_UNKNOWN_ENCODING);
    assert(written == 77 && memcmp(words, before, sizeof(before)) == 0);
    bad = base; bad.sequence_index = 126;
    assert(sgx544_usse_fragment_codegen_emit(&bad, words, 28, &written) == SGX544_INVALID_LAYOUT);
    assert(written == 77 && memcmp(words, before, sizeof(before)) == 0);
    bad = extended; bad.raw_insert_word = 5;
    assert(sgx544_usse_fragment_codegen_emit(&bad, words, 28, &written) == SGX544_INVALID_LAYOUT);
    assert(written == 77 && memcmp(words, before, sizeof(before)) == 0);
    assert(sgx544_usse_fragment_codegen_emit(&base, words, 21, &written) == SGX544_OUTPUT_TOO_SMALL);
    assert(written == 77 && memcmp(words, before, sizeof(before)) == 0);
    assert(sgx544_usse_fragment_codegen_emit(NULL, words, 28, &written) == SGX544_INVALID_ARGUMENT);
    assert(sgx544_usse_fragment_codegen_emit(&base, NULL, 28, &written) == SGX544_INVALID_ARGUMENT);
    assert(sgx544_usse_fragment_codegen_emit(&base, words, 28, NULL) == SGX544_INVALID_ARGUMENT);
    assert(written == 77 && memcmp(words, before, sizeof(before)) == 0);

    bad = base; bad.sequence_index = 125;
    assert(sgx544_usse_fragment_codegen_emit(&bad, words, 28, &written) == SGX544_OK);
    assert(written == 22);
    bad = extended; bad.sequence_index = 125;
    assert(sgx544_usse_fragment_codegen_emit(&bad, words, 28, &written) == SGX544_OK);
    assert(written == 28);
    return 0;
}
