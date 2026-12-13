#include "sgx544/heaps.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct expected_heap {
    uint32_t id;
    uint32_t name_offset;
    uint32_t bs_name_offset;
    uint32_t base;
    uint32_t size;
    uint32_t attributes;
    uint32_t heap_type;
    uint32_t page_size;
    uint32_t x_tile_stride;
    uint32_t word_offset;
    const char *name;
    const char *bs_name;
};

static void
test_p5200_heap_records(void)
{
    static const struct expected_heap expected[] = {
        {0x07000000, 0x3823, 0x382b, 0x10000000, 0xb4fff000,
         0x14200, 0, 0x1000, 0, 0x00, "General", "General BS"},
        {0x0700000e, 0x3836, 0x3840, 0xc5000000, 0x0cfff000,
         0x14200, 0, 0x1000, 2, 0x0b, "VPB Tiled", "VPB Tiled BS"},
        {0x07000001, 0x384d, 0x3855, 0xe2000000, 0x0cfff000,
         0x24200, 0, 0x1000, 0, 0x16, "TA Data", "TA Data BS"},
        {0x07000002, 0x3860, 0x386c, 0xf2000000, 0x0007f000,
         0x24200, 3, 0x1000, 0, 0x21, "Kernel Code", "Kernel Code BS"},
        {0x07000003, 0x387b, 0x3886, 0xf4000000, 0x04fff000,
         0x24200, 3, 0x1000, 0, 0x2c, "KernelData", "KernelData BS"},
        {0x07000004, 0x3894, 0x38a4, 0xf9000000, 0x04fff000,
         0x14200, 0, 0x1000, 0, 0x37, "PixelShaderUSSE", "PixelShaderUSSE BS"},
        {0x07000005, 0x38b7, 0x38c8, 0xfe000000, 0x01fff000,
         0x14200, 0, 0x1000, 0, 0x42, "VertexShaderUSSE", "VertexShaderUSSE BS"},
        {0x07000006, 0x38dc, 0x38ed, 0xf0000000, 0x01fff000,
         0x14200, 0, 0x1000, 0, 0x4d, "PDSPixelCodeData", "PDSPixelCodeData BS"},
        {0x07000007, 0x3901, 0x3913, 0xf2400000, 0x01bff000,
         0x14200, 0, 0x1000, 0, 0x58, "PDSVertexCodeData", "PDSVertexCodeData BS"},
        {0x07000008, 0x3928, 0x3936, 0xef000000, 0x00fff000,
         0x24200, 3, 0x1000, 0, 0x63, "CacheCoherent", "CacheCoherent BS"},
        {0x07000009, 0x3947, 0x395b, 0xd2000000, 0,
         0x24200, 3, 0x1000, 0, 0x6e, "Shared 3DParameters", "Shared 3DParameters BS"},
        {0x0700000a, 0x3972, 0x398a, 0xd2000000, 0x0ffff000,
         0x14200, 0, 0x1000, 0, 0x79, "Percontext 3DParameters", "Percontext 3DParameters BS"},
        {0x0700000c, 0x39a5, 0x39a8, 0x00100000, 0x07eff000,
         0x14200, 3, 0x1000, 0, 0x84, "2D", "2D BS"}
    };
    size_t count = 0;
    const struct sgx544_heap_description *heaps =
        sgx544_p5200_heap_descriptions(&count);

    assert(count == sizeof(expected) / sizeof(expected[0]));
    for (size_t i = 0; i < count; ++i) {
        assert(heaps[i].id == expected[i].id);
        assert(heaps[i].name_section_offset == expected[i].name_offset);
        assert(heaps[i].backing_store_name_section_offset ==
               expected[i].bs_name_offset);
        assert(heaps[i].base_value == expected[i].base);
        assert(heaps[i].size_bytes == expected[i].size);
        assert(heaps[i].raw_attributes == expected[i].attributes);
        assert(heaps[i].raw_heap_type == expected[i].heap_type);
        assert(heaps[i].raw_heap_handle == 0);
        assert(heaps[i].raw_local_allocator == 0);
        assert(heaps[i].data_page_size_bytes == expected[i].page_size);
        assert(heaps[i].x_tile_stride == expected[i].x_tile_stride);
        assert(heaps[i].entry_word_offset == expected[i].word_offset);
        assert(heaps[i].evidence == SGX544_EVIDENCE_CONFIRMED_STATIC);
        assert(strcmp(heaps[i].name, expected[i].name) == 0);
        assert(strcmp(heaps[i].backing_store_name, expected[i].bs_name) == 0);
        assert(heaps[i].source != NULL && heaps[i].note != NULL);
        assert((heaps[i].base_value & 0xfffu) == 0);
        assert((heaps[i].size_bytes & 0xfffu) == 0);
        assert((uint64_t)heaps[i].base_value + heaps[i].size_bytes <=
               UINT64_C(0x100000000));
    }

    for (size_t i = 0; i < count; ++i) {
        uint64_t start_i = heaps[i].base_value;
        uint64_t end_i = start_i + heaps[i].size_bytes;
        if (heaps[i].size_bytes == 0)
            continue;
        for (size_t j = i + 1; j < count; ++j) {
            uint64_t start_j = heaps[j].base_value;
            uint64_t end_j = start_j + heaps[j].size_bytes;
            if (heaps[j].size_bytes == 0)
                continue;
            assert(end_i <= start_j || end_j <= start_i);
        }
    }

    assert(sgx544_p5200_heap_descriptions(NULL) == heaps);
}

int
main(void)
{
    test_p5200_heap_records();
    puts("SGX544 P5200 heap observations: PASS");
    return 0;
}
