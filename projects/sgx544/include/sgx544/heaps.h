#ifndef SGX544_HEAPS_H
#define SGX544_HEAPS_H

#include "sgx544/registers.h"

#include <stddef.h>
#include <stdint.h>

/* One P5200 heap record observed in the SGXRegisterDevice kernel table.
 * Numeric fields retain the observed values. The word names mirror the
 * public DEVICE_MEMORY_HEAP_INFO layout cross-reference; P5200 runtime use
 * of the kernel-handle and local-arena fields has not been traced here. */
struct sgx544_heap_description {
    uint32_t id;
    uint32_t name_section_offset;
    uint32_t backing_store_name_section_offset;
    uint32_t base_value;
    uint32_t size_bytes;
    uint32_t raw_attributes;
    uint32_t raw_heap_type;
    uint32_t raw_heap_handle;
    uint32_t raw_local_allocator;
    uint32_t data_page_size_bytes;
    uint32_t x_tile_stride;
    uint32_t entry_word_offset;
    enum sgx544_evidence_level evidence;
    const char *name;
    const char *backing_store_name;
    const char *source;
    const char *note;
};

/* P5200-only static observations of all 13 records built by
 * SGXRegisterDevice. Base values remain raw until P5200 runtime mappings are
 * observed. */
const struct sgx544_heap_description *
sgx544_p5200_heap_descriptions(size_t *count);

#endif
