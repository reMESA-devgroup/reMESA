#include "sgx544/capabilities.h"
#include "sgx544/draw_count.h"
#include "sgx544/heaps.h"
#include "sgx544/registers.h"
#include "sgx544/stream.h"
#include "sgx544/usp.h"
#include "sgx544/phas.h"
#include "sgx544/pds_aux.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *
read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    uint8_t *data;
    long length;

    if (file == NULL)
        return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = malloc((size_t)length == 0 ? 1u : (size_t)length);
    if (data == NULL || fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return data;
}

static int
fail_status(enum sgx544_status status)
{
    fprintf(stderr, "sgx544-inspect: %s\n", sgx544_status_string(status));
    return 2;
}

static int
parse_u32(const char *text, uint32_t *value)
{
    char *end;
    unsigned long long parsed;

    errno = 0;
    parsed = strtoull(text, &end, 0);
    if (errno != 0 || end == text || *end != '\0' || parsed > UINT32_MAX)
        return 0;
    *value = (uint32_t)parsed;
    return 1;
}

int
main(int argc, char **argv)
{
    uint8_t *data;
    size_t size;
    enum sgx544_status status;

    if (argc == 4 && strcmp(argv[1], "p5200-gl-drawarrays-word0") == 0) {
        uint32_t mode;
        uint32_t requested_count;
        uint32_t word0;
        if (!parse_u32(argv[2], &mode) ||
            !parse_u32(argv[3], &requested_count) ||
            !sgx544_p5200_gl_drawarrays_word0_candidate(mode, requested_count,
                                                        &word0)) {
            fprintf(stderr,
                    "sgx544-inspect: expected a raw mode in 0..6 and a "
                    "32-bit unsigned count\n");
            return 2;
        }
        printf("raw-mode=%" PRIu32 " requested-count=%" PRIu32
               " candidate-word0=0x%08" PRIx32
               " (partial; runtime dispatch and VDM meaning unknown)\n",
               mode, requested_count, word0);
        return 0;
    }

    if (argc == 4 && strcmp(argv[1], "p5200-gl-work-count") == 0) {
        uint32_t mode;
        uint32_t requested_count;
        uint32_t helper_output;
        if (!parse_u32(argv[2], &mode) ||
            !parse_u32(argv[3], &requested_count) ||
            !sgx544_p5200_draw_count_helper(mode, requested_count,
                                            &helper_output)) {
            fprintf(stderr,
                    "sgx544-inspect: expected a raw mode in 0..6 and a "
                    "32-bit unsigned count\n");
            return 2;
        }
        printf("raw-mode=%" PRIu32 " requested-count=%" PRIu32
               " helper-output=%" PRIu32 " (raw; hardware meaning unknown)\n",
               mode, requested_count, helper_output);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "p5200-heaps") == 0) {
        size_t count;
        const struct sgx544_heap_description *heaps =
            sgx544_p5200_heap_descriptions(&count);
        for (size_t i = 0; i < count; ++i) {
            printf("record-word=0x%02" PRIx32 " id=0x%08" PRIx32
                   " name=\"%s\" backing-store=\"%s\" "
                   "base=0x%08" PRIx32 " size=0x%08" PRIx32
                   " attributes=0x%08" PRIx32 " heap-type-raw=%" PRIu32
                   " handle-raw=0x%08" PRIx32 " allocator-raw=0x%08" PRIx32
                   " data-page-size=0x%08" PRIx32 " x-tile-stride=%" PRIu32
                   " name-section-offset=0x%04" PRIx32
                   " bs-section-offset=0x%04" PRIx32 "\n",
                   heaps[i].entry_word_offset, heaps[i].id, heaps[i].name,
                   heaps[i].backing_store_name, heaps[i].base_value,
                   heaps[i].size_bytes, heaps[i].raw_attributes,
                   heaps[i].raw_heap_type, heaps[i].raw_heap_handle,
                   heaps[i].raw_local_allocator, heaps[i].data_page_size_bytes,
                   heaps[i].x_tile_stride, heaps[i].name_section_offset,
                   heaps[i].backing_store_name_section_offset);
        }
        return 0;
    }

    if (argc != 3) {
        fprintf(stderr,
                "usage: %s {phas-asm|phas-dis|pds-aux|program-bytes|ccb-records|kick-lists|staging|usp} FILE\n"
                "       %s p5200-heaps\n"
                "       %s p5200-gl-work-count MODE COUNT\n"
                "       %s p5200-gl-drawarrays-word0 MODE COUNT\n"
                "program-bytes emits byte-preserving .byte directives; it does not decode ISA.\n"
                "pds-aux reads 16 raw little-endian descriptor dwords and reports one observed emitter subset.\n",
                argv[0], argv[0], argv[0], argv[0]);
        return 2;
    }
    int assemble = !strcmp(argv[1], "phas-asm");
    if (assemble || !strcmp(argv[1], "phas-dis")) {
        FILE *input = fopen(argv[2], "rb");
        if (!input) {
            perror(argv[2]);
            return 2;
        }
        status = sgx544_phas_translate(input, stdout, assemble);
        fclose(input);
        return status == SGX544_OK ? 0 : fail_status(status);
    }
    data = read_file(argv[2], &size);
    if (data == NULL) {
        fprintf(stderr, "sgx544-inspect: cannot read %s: %s\n", argv[2],
                strerror(errno));
        return 2;
    }
    if (strcmp(argv[1], "usp") == 0) {
        struct sgx544_usp_view view;
        enum sgx544_usp_status usp_status =
            sgx544_usp_parse_container(data, size, &view);
        if (usp_status == SGX544_USP_OK || usp_status == SGX544_USP_PARTIAL) {
            printf("magic=0x%08" PRIx32 " version=0x%08" PRIx32
                   " declared-body-bytes=%" PRIu32 "\n",
                   sgx544_read_le32(data), sgx544_read_le32(data + 4u),
                   sgx544_read_le32(data + 8u));
            printf("type1 raw-word-array-count=%" PRIu32 " @0x%zx\n",
                   view.word_array_count, view.word_array_offset);
            printf("type1 records-a=%u @0x%zx records-b=%" PRIu32
                   " @0x%zx records-c=%u @0x%zx short-records=%u @0x%zx\n",
                   view.record_a_count, view.record_a_offset,
                   view.record_b_count, view.record_b_offset,
                   view.record_c_count, view.record_c_offset,
                   view.short_record_count, view.short_records_offset);
            printf("type1 bitmap-a-present=%s bits=%u bytes=%zu @0x%zx; "
                   "bitmap-bits=%u bytes=%zu @0x%zx; pairs=%u @0x%zx\n",
                   view.optional_bitmap_present ? "yes" : "no",
                   view.optional_bitmap_bits, view.optional_bitmap_bytes,
                   view.optional_bitmap_offset, view.bitmap_bits,
                   view.bitmap_bytes, view.bitmap_offset, view.pair_count,
                   view.pairs_offset);
            printf("record-count=%zu terminal-tag=8 @0x%zx parse=%s\n",
                   view.record_count, view.terminal_tag_offset,
                   sgx544_usp_status_string(usp_status));
            for (size_t tag = 1; tag <= 8u; ++tag) {
                if (view.tag_counts[tag] != 0u)
                    printf("tag-%zu count=%" PRIu32 "%s\n", tag,
                           view.tag_counts[tag], tag >= 2u && tag <= 7u
                               ? " (payload semantics opaque)" : "");
            }
            if (usp_status == SGX544_USP_PARTIAL)
                puts("tag 2..7 payloads are framing-only; no USSE2 decoding is claimed");
        } else {
            fprintf(stderr, "sgx544-inspect: %s\n",
                    sgx544_usp_status_string(usp_status));
            free(data);
            return 2;
        }
        free(data);
        return 0;
    } else if (strcmp(argv[1], "pds-aux") == 0) {
        struct sgx544_pds_aux_descriptor descriptor;
        struct sgx544_pds_aux_result result;
        _Alignas(16) uint8_t generated[512];
        if (size != SGX544_PDS_AUX_DESCRIPTOR_WORDS * 4u) {
            status = size < SGX544_PDS_AUX_DESCRIPTOR_WORDS * 4u
                         ? SGX544_TRUNCATED : SGX544_INVALID_LAYOUT;
        } else {
            for (size_t i = 0; i < SGX544_PDS_AUX_DESCRIPTOR_WORDS; ++i)
                descriptor.words[i] = sgx544_read_le32(data + i * 4u);
            memset(generated, 0xa5, sizeof(generated));
            status = sgx544_pds_aux_emit(&descriptor, generated,
                                         sizeof(generated), &result);
            if (status == SGX544_OK) {
                printf("data-span-dwords=%" PRIu32
                       " code-offset=0x%zx total-bytes=0x%zx\n",
                       result.data_span_dwords, result.code_offset_bytes,
                       result.total_bytes);
                for (size_t i = 0; i < result.data_write_count; ++i) {
                    printf("data-write offset=0x%04x word=0x%08" PRIx32 "\n",
                           result.data_writes[i].dword_offset * 4u,
                           result.data_writes[i].value);
                }
                for (size_t i = 0; i < result.code_word_count; ++i) {
                    struct sgx544_pds_aux_pattern_fields fields;
                    uint32_t word = result.code_words[i];
                    status = sgx544_pds_aux_decode_pattern(word, &fields);
                    if (status != SGX544_OK)
                        break;
                    printf("code[%zu] offset=0x%04zx word=0x%08" PRIx32,
                           i, result.code_offset_bytes + i * 4u, word);
                    switch (fields.pattern) {
                    case SGX544_PDS_AUX_PATTERN_7018113:
                        printf(" pattern=0x7018113 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7600BB3:
                        printf(" pattern=0x7600bb3 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7800006:
                        printf(" pattern=0x7800006 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7000105:
                        printf(" pattern=0x7000105 slot-a=%u slot-b=%u\n",
                               fields.slot_a, fields.slot_b);
                        break;
                    case SGX544_PDS_AUX_PATTERN_TERMINATOR:
                        printf(" pattern=terminator-literal\n");
                        break;
                    }
                }
            }
        }
    } else if (strcmp(argv[1], "program-bytes") == 0) {
        status = sgx544_disassemble_bytes(data, size, stdout);
    } else if (strcmp(argv[1], "ccb-records") == 0) {
        struct sgx544_ccb_record records[SGX544_CCB_RING_CAPACITY_OBSERVED];
        size_t count = 0;
        size_t i;
        size_t j;
        status = sgx544_parse_ccb_records(data, size, records,
                                           SGX544_CCB_RING_CAPACITY_OBSERVED,
                                           &count);
        if (status == SGX544_OK) {
            for (i = 0; i < count; ++i) {
                printf("record[%zu]", i);
                for (j = 0; j < SGX544_CCB_WORD_COUNT; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, records[i].words[j]);
                putchar('\n');
            }
        }
    } else if (strcmp(argv[1], "kick-lists") == 0) {
        struct sgx544_kick_lists lists;
        size_t i;
        size_t j;
        status = sgx544_parse_kick_lists(data, size, &lists);
        if (status == SGX544_OK) {
            printf("List-A count=%" PRIu32 " (three raw dwords each)\n",
                   lists.count_a);
            printf("List-B count=%" PRIu32 " (three raw dwords each)\n",
                   lists.count_b);
            for (i = 0; i < lists.count_a; ++i) {
                printf("A[%zu]", i);
                for (j = 0; j < 3; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, lists.list_a[i].words[j]);
                putchar('\n');
            }
            for (i = 0; i < lists.count_b; ++i) {
                printf("B[%zu]", i);
                for (j = 0; j < 3; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, lists.list_b[i].words[j]);
                putchar('\n');
            }
        }
    } else if (strcmp(argv[1], "staging") == 0) {
        struct sgx544_staging_block block;
        size_t i;
        status = sgx544_parse_staging_block(data, size, &block);
        if (status == SGX544_OK) {
            printf("List-A count=%" PRIu32 "; List-B count=%" PRIu32
                   "; block-size=0x%x\n", block.count_a, block.count_b,
                   SGX544_STAGE_BYTES);
            for (i = 0; i < block.count_a; ++i)
                printf("A[%zu] 0x%08" PRIx32 " 0x%08" PRIx32 "\n", i,
                       block.list_a[i].words[0], block.list_a[i].words[1]);
            for (i = 0; i < block.count_b; ++i)
                printf("B[%zu] 0x%08" PRIx32 " 0x%08" PRIx32 "\n", i,
                       block.list_b[i].words[0], block.list_b[i].words[1]);
        }
    } else {
        free(data);
        fprintf(stderr, "sgx544-inspect: unknown mode %s\n", argv[1]);
        return 2;
    }
    free(data);
    return status == SGX544_OK ? 0 : fail_status(status);
}
