// SPDX-License-Identifier: MIT
#ifndef SGX544_PDS_SECONDARY_H
#define SGX544_PDS_SECONDARY_H

#include "sgx544/stream.h"

struct sgx544_pds_aux_descriptor;

#ifdef __cplusplus
extern "C" {
#endif

/* Bit-level transforms observed in the P5200 GLES secondary-attribute path.
 * The function names here are neutral and do not assign source types or
 * architectural PDS meaning. */
uint32_t sgx544_pds_secondary_convert_word16(uint32_t float_word);
uint32_t sgx544_pds_secondary_convert_word10(uint32_t float_word);

/* Insert the selected low bits of value into an existing word. Width is one
 * of the observed 10- or 16-bit paths; shifts are caller-provided record
 * fields. Other destination bits are preserved. */
enum sgx544_status sgx544_pds_secondary_insert_field(
    uint32_t existing_word, uint32_t value,
    uint8_t width, uint8_t source_shift, uint8_t destination_shift,
    uint32_t *result_word);

/* Reproduce the raw vertex secondary-upload reference word observed in
 * FUN_00068fe0. task_gpu_address comes from the allocation descriptor stored
 * at stage+0x190; raw_count_2a is read from the finalized object at +0x2a.
 * This is a caller-side field transform, not a decoded PDS instruction. */
enum sgx544_status sgx544_pds_secondary_upload_ref_encode(
    uint32_t vertex_heap_base, uint32_t task_gpu_address,
    uint16_t raw_count_2a, uint32_t *word);

/* Apply the observed FUN_00068fe0 vertex-path values to an auxiliary-emitter
 * descriptor. Words 9, 13, 14 and 15 are set; all other words are preserved. */
enum sgx544_status sgx544_pds_secondary_upload_ref_apply(
    uint32_t vertex_heap_base, uint32_t task_gpu_address,
    uint16_t raw_count_2a,
    struct sgx544_pds_aux_descriptor *descriptor);

#ifdef __cplusplus
}
#endif

#endif
