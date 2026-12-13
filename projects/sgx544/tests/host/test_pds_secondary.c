// SPDX-License-Identifier: MIT
#include "sgx544/pds_secondary.h"
#include "sgx544/pds_aux.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void
test_word16_vectors(void)
{
    static const struct {
        uint32_t input;
        uint32_t expected;
    } vectors[] = {
        {0x00000000u, 0x00000000u},
        {0x80000000u, 0x00000000u},
        {0x3f800000u, 0x00003c00u},
        {0xbf800000u, 0xffffbc00u},
        {0x3fc00000u, 0x00003e00u},
        {0x33800000u, 0x00000001u},
        {0x33000000u, 0x00000001u},
        {0x32800000u, 0x00000000u},
        {0x477fe000u, 0x00007bffu},
        {0x47ffe000u, 0x00007fffu},
        {0xc7ffe000u, 0xffffffffu},
        {0x7fc00000u, 0x00007fffu},
        {0xffc00000u, 0x00007fffu}
    };

    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i)
        assert(sgx544_pds_secondary_convert_word16(vectors[i].input) ==
               vectors[i].expected);
}

static void
test_word10_vectors(void)
{
    static const struct {
        uint32_t input;
        uint32_t expected;
    } vectors[] = {
        {0x00000000u, 0x00000000u},
        {0x3f000000u, 0x00000080u},
        {0x3f800000u, 0x000000ffu},
        {0xbf800000u, 0xffff0301u},
        {0x40000000u, 0x000001feu},
        {0xc0000000u, 0xffff0202u},
        {0x3b008087u, 0x00000000u},
        {0x3b008088u, 0x00000001u},
        {0xbb008088u, 0xffff03ffu},
        {0x7f800000u, 0x00000000u}
    };

    for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i)
        assert(sgx544_pds_secondary_convert_word10(vectors[i].input) ==
               vectors[i].expected);
}

static void
test_field_insert_preserves_neighbors(void)
{
    uint32_t result = 0;

    assert(sgx544_pds_secondary_insert_field(
               0xa5a5a5a5u, 0xdead3e00u, 16, 4, 8, &result) == SGX544_OK);
    assert(result == 0xa5a3e0a5u);
    assert(sgx544_pds_secondary_insert_field(
               0xdeadbeefu, 0x301u, 10, 1, 4, &result) == SGX544_OK);
    assert(result == 0xdeadb80fu);

    result = 0x12345678u;
    assert(sgx544_pds_secondary_insert_field(
               0xffffffffu, 1, 16, 17, 0, &result) ==
           SGX544_INVALID_LAYOUT);
    assert(result == 0x12345678u);
    assert(sgx544_pds_secondary_insert_field(
               0xffffffffu, 1, 10, 0, 24, &result) ==
           SGX544_INVALID_LAYOUT);
    assert(result == 0x12345678u);
}

static void
test_secondary_upload_reference_word(void)
{
    uint32_t word = 0x12345678u;

    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000000u, 0x10000000u, 0, &word) == SGX544_OK);
    assert(word == 0x0000000au);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000000u, 0x10000000u, 4, &word) == SGX544_OK);
    assert(word == 0x0100000au);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000000u, 0x1000a3f8u, 5, &word) == SGX544_OK);
    assert(word == 0x020147fau);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0, 0x02fffff8u, 0, &word) == SGX544_OK);
    assert(word == 0x00ffffffu);

    word = 0x12345678u;
    assert(sgx544_pds_secondary_upload_ref_encode(
               0, 0x03000000u, 0, &word) == SGX544_INVALID_LAYOUT);
    assert(word == 0x12345678u);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000000u, 0x10000009u, 0, &word) ==
           SGX544_INVALID_LAYOUT);
    assert(word == 0x12345678u);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000008u, 0x10000000u, 0, &word) ==
           SGX544_INVALID_LAYOUT);
    assert(word == 0x12345678u);
    assert(sgx544_pds_secondary_upload_ref_encode(
               0x10000000u, 0x10000000u, 0, NULL) ==
           SGX544_INVALID_ARGUMENT);
}

static void
test_secondary_upload_reference_aux_mapping(void)
{
    struct sgx544_pds_aux_descriptor descriptor = {{0}};
    struct sgx544_pds_aux_descriptor before;
    struct sgx544_pds_aux_result result;
    _Alignas(16) uint8_t output[128];
    const uint32_t reference_word = 0x020147fau;

    descriptor.words[2] = 1;
    descriptor.words[3] = 0x11111111u;
    descriptor.words[4] = 0x22222222u;
    assert(sgx544_pds_secondary_upload_ref_apply(
               0x10000000u, 0x1000a3f8u, 5, &descriptor) == SGX544_OK);
    assert(descriptor.words[2] == 1u);
    assert(descriptor.words[3] == 0x11111111u);
    assert(descriptor.words[4] == 0x22222222u);
    assert(descriptor.words[9] == 1u);
    assert(descriptor.words[13] == reference_word);
    assert(descriptor.words[14] == 2u);
    assert(descriptor.words[15] == 0u);

    memset(output, 0xa5, sizeof(output));
    assert(sgx544_pds_aux_emit(&descriptor, output, sizeof(output), &result) ==
           SGX544_OK);
    assert(result.data_write_count == 5u);
    assert(result.data_writes[2].dword_offset == 4u);
    assert(result.data_writes[2].value == reference_word);
    assert(result.data_writes[3].dword_offset == 5u);
    assert(result.data_writes[3].value == 2u);
    assert(result.data_writes[4].dword_offset == 2u);
    assert(result.data_writes[4].value == 0u);

    before = descriptor;
    assert(sgx544_pds_secondary_upload_ref_apply(
               0x10000000u, 0x13000000u, 5, &descriptor) ==
           SGX544_INVALID_LAYOUT);
    assert(memcmp(&descriptor, &before, sizeof(descriptor)) == 0);
}

int
main(void)
{
    test_word16_vectors();
    test_word10_vectors();
    test_field_insert_preserves_neighbors();
    test_secondary_upload_reference_word();
    test_secondary_upload_reference_aux_mapping();
    return 0;
}
