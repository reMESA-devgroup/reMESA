#include "sgx544/heaps.h"

#define P5200_HEAP_NOTE \
    "P5200 initial heap record; public DEVICE_MEMORY_HEAP_INFO layout " \
    "and Services attribute names are cross-references, not runtime proof."

#define P5200_HEAP(ID, NAME_OFF, BS_OFF, BASE, SIZE, ATTRS, TYPE, PAGE, TILE, \
                   WORD, NAME, BS_NAME) \
    { \
        .id = UINT32_C(ID), \
        .name_section_offset = UINT32_C(NAME_OFF), \
        .backing_store_name_section_offset = UINT32_C(BS_OFF), \
        .base_value = UINT32_C(BASE), \
        .size_bytes = UINT32_C(SIZE), \
        .raw_attributes = UINT32_C(ATTRS), \
        .raw_heap_type = UINT32_C(TYPE), \
        .raw_heap_handle = UINT32_C(0), \
        .raw_local_allocator = UINT32_C(0), \
        .data_page_size_bytes = UINT32_C(PAGE), \
        .x_tile_stride = UINT32_C(TILE), \
        .entry_word_offset = UINT32_C(WORD), \
        .evidence = SGX544_EVIDENCE_CONFIRMED_STATIC, \
        .name = NAME, \
        .backing_store_name = BS_NAME, \
        .source = "P5200 pvrsgx.ko, SGXRegisterDevice, .text+0x2a480", \
        .note = P5200_HEAP_NOTE \
    }

/* This is the order of the 13 records written by SGXRegisterDevice. The
 * section offsets are relocation addends into .rodata.str1.1. */
static const struct sgx544_heap_description p5200_heaps[] = {
    P5200_HEAP(0x07000000, 0x3823, 0x382b, 0x10000000, 0xb4fff000,
               0x00014200, 0, 0x1000, 0, 0x00, "General", "General BS"),
    P5200_HEAP(0x0700000e, 0x3836, 0x3840, 0xc5000000, 0x0cfff000,
               0x00014200, 0, 0x1000, 2, 0x0b, "VPB Tiled", "VPB Tiled BS"),
    P5200_HEAP(0x07000001, 0x384d, 0x3855, 0xe2000000, 0x0cfff000,
               0x00024200, 0, 0x1000, 0, 0x16, "TA Data", "TA Data BS"),
    P5200_HEAP(0x07000002, 0x3860, 0x386c, 0xf2000000, 0x0007f000,
               0x00024200, 3, 0x1000, 0, 0x21, "Kernel Code", "Kernel Code BS"),
    P5200_HEAP(0x07000003, 0x387b, 0x3886, 0xf4000000, 0x04fff000,
               0x00024200, 3, 0x1000, 0, 0x2c, "KernelData", "KernelData BS"),
    P5200_HEAP(0x07000004, 0x3894, 0x38a4, 0xf9000000, 0x04fff000,
               0x00014200, 0, 0x1000, 0, 0x37, "PixelShaderUSSE", "PixelShaderUSSE BS"),
    P5200_HEAP(0x07000005, 0x38b7, 0x38c8, 0xfe000000, 0x01fff000,
               0x00014200, 0, 0x1000, 0, 0x42, "VertexShaderUSSE", "VertexShaderUSSE BS"),
    P5200_HEAP(0x07000006, 0x38dc, 0x38ed, 0xf0000000, 0x01fff000,
               0x00014200, 0, 0x1000, 0, 0x4d, "PDSPixelCodeData", "PDSPixelCodeData BS"),
    P5200_HEAP(0x07000007, 0x3901, 0x3913, 0xf2400000, 0x01bff000,
               0x00014200, 0, 0x1000, 0, 0x58, "PDSVertexCodeData", "PDSVertexCodeData BS"),
    P5200_HEAP(0x07000008, 0x3928, 0x3936, 0xef000000, 0x00fff000,
               0x00024200, 3, 0x1000, 0, 0x63, "CacheCoherent", "CacheCoherent BS"),
    P5200_HEAP(0x07000009, 0x3947, 0x395b, 0xd2000000, 0x00000000,
               0x00024200, 3, 0x1000, 0, 0x6e, "Shared 3DParameters", "Shared 3DParameters BS"),
    P5200_HEAP(0x0700000a, 0x3972, 0x398a, 0xd2000000, 0x0ffff000,
               0x00014200, 0, 0x1000, 0, 0x79, "Percontext 3DParameters", "Percontext 3DParameters BS"),
    P5200_HEAP(0x0700000c, 0x39a5, 0x39a8, 0x00100000, 0x07eff000,
               0x00014200, 3, 0x1000, 0, 0x84, "2D", "2D BS")
};

#undef P5200_HEAP
#undef P5200_HEAP_NOTE

const struct sgx544_heap_description *
sgx544_p5200_heap_descriptions(size_t *count)
{
    if (count != NULL)
        *count = sizeof(p5200_heaps) / sizeof(p5200_heaps[0]);
    return p5200_heaps;
}
