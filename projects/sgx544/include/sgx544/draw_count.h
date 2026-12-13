#ifndef SGX544_DRAW_COUNT_H
#define SGX544_DRAW_COUNT_H

#include <stdbool.h>
#include <stdint.h>

/* Reproduces the raw numeric result of the helper at P5200 libGLESv2 ELF
 * VA 0x1c990 for modes 0..6. Its hardware meaning is unknown. */
bool sgx544_p5200_draw_count_helper(uint32_t raw_mode,
                                   uint32_t requested_count,
                                   uint32_t *helper_output);

/* Reproduces word 0 for the candidate glDrawArrays -> worker 0x1f6c0 path.
 * This is one observed word, not a complete VDM packet. */
bool sgx544_p5200_gl_drawarrays_word0_candidate(uint32_t raw_mode,
                                               uint32_t requested_count,
                                               uint32_t *word0);

#endif
