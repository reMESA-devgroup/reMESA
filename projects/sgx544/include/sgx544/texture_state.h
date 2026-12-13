// SPDX-License-Identifier: MIT
#ifndef SGX544_TEXTURE_STATE_H
#define SGX544_TEXTURE_STATE_H

#include "sgx544/stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_TEXTURE_PARAMETER_WORD_COUNT 18u
#define SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT 17u

/* Raw outputs of PVRUniFlexUnpackTextureStateConstantOffset. The original
 * helper conditionally leaves raw_selector/raw_auxiliary untouched; callers
 * can seed those fields to preserve that behavior. Their hardware meanings
 * have not been established. */
struct sgx544_texture_state_offset_fields {
    uint32_t raw_class;
    uint32_t raw_group_index;
    uint32_t raw_selector;
    uint32_t raw_auxiliary;
};

/* Reproduces the P5200 libusc helper's raw offset decomposition. The input
 * parameter is intentionally unnamed semantically; see
 * docs/TEXTURE-STATE-CONSTANTS.md. */
enum sgx544_status sgx544_texture_state_offset_unpack(
    uint32_t raw_parameter, uint32_t raw_offset,
    struct sgx544_texture_state_offset_fields *out);

/* Separately reproduces the Onda V972 SGX544 rev. 115 DDK 1.10 libusc
 * export. Its divisor and raw class boundaries differ from the P5200 DDK
 * 1.12 helper above; see docs/ONDA-V972-REV115-DWARF.pt-BR.md. */
enum sgx544_status sgx544_onda_v972_texture_state_offset_unpack(
    uint32_t raw_parameter, uint32_t raw_offset,
    struct sgx544_texture_state_offset_fields *out);

/* Initializes the 18 raw dwords written by PVRUniFlexInitTextureParameters.
 * Words beyond this prefix are left untouched. */
enum sgx544_status sgx544_texture_parameters_init(
    uint32_t *words, size_t word_count);

/* Writes only the 17 dwords observed in the Onda V972 DDK 1.10 export.
 * A following dword is not written by that function. */
enum sgx544_status sgx544_onda_v972_texture_parameters_init(
    uint32_t *words, size_t word_count);

#ifdef __cplusplus
}
#endif

#endif
