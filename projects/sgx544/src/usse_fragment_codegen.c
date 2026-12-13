// SPDX-License-Identifier: MIT
#include "sgx544/usse_fragment_codegen.h"

enum sgx544_status
sgx544_usse_fragment_codegen_emit(
    const struct sgx544_usse_fragment_codegen_args *args,
    uint32_t *words, size_t capacity_words, size_t *written_words)
{
    if (!args || !words || !written_words) return SGX544_INVALID_ARGUMENT;
    if (args->raw_table_selector > 2) return SGX544_UNKNOWN_ENCODING;
    if (args->sequence_index > 125) return SGX544_INVALID_LAYOUT;

    uint32_t index = args->sequence_index;
    uint32_t next = index + 1;
    uint32_t after_next = index + 2;
    if (args->raw_layout_flag && (args->raw_insert_word & 1u))
        return SGX544_INVALID_LAYOUT;

    size_t tail_words = (args->raw_pair_variant == 0 && args->raw_layout_flag != 0) ? 6 : 2;
    if (args->raw_terminator_flag) tail_words += 2;
    const size_t required = 20 + tail_words;
    if (capacity_words < required) return SGX544_OUTPUT_TOO_SMALL;

    /* The source selects table indices 0, 1, and 3 for raw selectors 0, 1, 2. */
    static const uint8_t table_a[3] = {0, 2, 1};
    static const uint32_t table_b[3] = {0, 0, 0};
    static const uint32_t table_c[3] = {0, 0x80, 0};
    uint32_t a = table_a[args->raw_table_selector];
    uint32_t b = table_b[args->raw_table_selector];
    uint32_t c = table_c[args->raw_table_selector];
    uint32_t index_bits = index << 21;
    uint32_t next_bits = next << 21;
    uint32_t after_next_bits = after_next << 21;
    uint32_t repeated_word = after_next | index_bits | (index << 14) | (next << 7);

    words[0] = index_bits | 0x00000004u;
    words[1] = 0xfca00000u;
    words[2] = next_bits | 0x60003680u;
    words[3] = 0x50a30008u;
    words[4] = after_next_bits | 0x60002880u;
    words[5] = 0x50a30008u;
    words[6] = repeated_word;
    words[7] = 0xa8800400u;
    words[8] = next_bits | 0x60002900u;
    words[9] = 0x50a30008u;
    words[10] = next | index_bits | 0x80000600u | (index << 14);
    words[11] = 0xa8820400u;
    words[12] = (args->raw_input_word & 0x001fffffu) | after_next_bits;
    words[13] = ((args->raw_input_word >> 17) & 0x000001f0u) |
                ((args->raw_input_word >> 26) << 12) | 0xfca00000u;
    words[14] = next_bits | 0x00000400u;
    words[15] = 0xfca00000u;
    words[16] = repeated_word;
    words[17] = 0xa8800480u;
    words[18] = next_bits | 0x00000008u;
    words[19] = 0xfca00040u;

    size_t cursor = 20;
    uint32_t helper_mode = args->raw_layout_flag ? 3 : 0;
    if (args->raw_pair_variant == 0) {
        if (helper_mode == 3) {
            words[cursor++] = 0x01000001u;
            words[cursor++] = 0xfa100000u;
            words[cursor++] = next * 0x80u | args->raw_insert_word |
                              (index << 14) | (a << 28);
            words[cursor++] = b | 0xf0a01802u;
            words[cursor++] = 0x01010101u;
            words[cursor++] = 0xfa100000u;
        } else {
            words[cursor++] = next * 0x80u | args->raw_insert_word |
                              (index << 14) | (a << 28);
            words[cursor++] = (helper_mode << 4) | 0xf0a00802u | b;
        }
    } else {
        words[cursor++] = next * 0x80u | (index << 14) |
                          (args->raw_insert_word << 21);
        words[cursor++] = (helper_mode << 4) | 0xe8a00802u | c;
    }

    if (args->raw_terminator_flag) {
        words[cursor++] = 0;
        words[cursor++] = args->raw_pair_variant ? 0xf9200000u : 0xf8200000u;
    }
    *written_words = cursor;
    return SGX544_OK;
}
