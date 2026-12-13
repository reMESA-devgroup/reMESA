// SPDX-License-Identifier: MIT
#ifndef SGX544_USSE_FRAGMENT_CODEGEN_H
#define SGX544_USSE_FRAGMENT_CODEGEN_H

#include "sgx544/stream.h"

/* Raw argument names mirror the observed P5200 FUN_00064d80 call frame.
 * Their hardware and ISA meanings are intentionally not assigned. */
struct sgx544_usse_fragment_codegen_args {
    uint32_t raw_input_word;       /* FUN_00064d80 param_1 */
    uint32_t raw_table_selector;   /* param_2: observed values 0, 1, 2 */
    uint32_t raw_insert_word;      /* param_3: ORed into generated words */
    uint32_t sequence_index;       /* param_4: plus 1 and 2 must fit 7 bits */
    uint32_t raw_layout_flag;      /* param_5: zero/nonzero selects a helper path */
    uint32_t raw_pair_variant;     /* param_6: zero/nonzero selects a word pair */
    uint32_t raw_terminator_flag;  /* param_7: zero/nonzero appends a word pair */
};

/* Reproduces the 20-word prefix and variable raw-word tail emitted by the
 * observed fragment shader code generator. It does not decode or name the
 * generated USSE instructions. written_words is unchanged on error. */
enum sgx544_status sgx544_usse_fragment_codegen_emit(
    const struct sgx544_usse_fragment_codegen_args *args,
    uint32_t *words, size_t capacity_words, size_t *written_words);

#endif
