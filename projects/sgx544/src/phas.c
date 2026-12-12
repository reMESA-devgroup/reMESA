// SPDX-License-Identifier: MIT
#include "sgx544/phas.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static const unsigned dependency[] = {0, 2, 1};

enum sgx544_status
sgx544_phas_inline(uint32_t base, uint32_t next, uint32_t units,
                   struct sgx544_phas *out)
{
    uint32_t delta = next - base;
    if (!out || next < base || (delta >> 23) > 15 || (delta & 7) || units > 1020)
        return SGX544_INVALID_ARGUMENT;
    *out = (struct sgx544_phas){
        .target = delta & 0x7fffffu,
        .amount = (units + 3u) & ~3u,
        .bit19 = 1, .bit11 = 1
    };
    return SGX544_OK;
}

enum sgx544_status
sgx544_phas_encode(const struct sgx544_phas *op, uint8_t *dst, size_t size)
{
    if (!op || !dst)
        return SGX544_INVALID_ARGUMENT;
    if (size < 8)
        return SGX544_OUTPUT_TOO_SMALL;
    if ((op->target & 7) || (op->amount & 3) || op->amount > 1020 ||
        op->dep > 2 || (op->bit13 | op->bit12 | op->last | op->bit19 | op->bit11) > 1 ||
        (op->bit11 && (op->target >= 0x800000u || op->dep || op->last ||
                       op->bit12 || op->bit13)) ||
        (op->last && (op->target | op->amount | op->dep | op->bit13 | op->bit12)))
        return SGX544_INVALID_LAYOUT;
    unsigned dep = op->last ? 7 : dependency[op->dep];
    uint32_t high = 0xfa440000u | (op->bit19 << 19) | (op->bit13 << 13) |
                    (op->bit12 << 12) | (op->bit11 << 11) | (dep << 8) | (op->amount >> 2);
    sgx544_write_le32(dst, op->target >> 3);
    sgx544_write_le32(dst + 4, high);
    return SGX544_OK;
}

enum sgx544_status
sgx544_phas_decode(const uint8_t *src, size_t size, struct sgx544_phas *op)
{
    if (!src || !op)
        return SGX544_INVALID_ARGUMENT;
    if (size < 8)
        return SGX544_TRUNCATED;
    uint32_t lo = sgx544_read_le32(src), hi = sgx544_read_le32(src + 4);
    unsigned dep = (hi >> 8) & 7;
    if (dep > 2 && dep != 7)
        return SGX544_INVALID_LAYOUT;
    struct sgx544_phas candidate = {
        lo << 3, (hi & 255) << 2, dep == 7 ? 0 : dependency[dep],
        (hi >> 13) & 1, (hi >> 12) & 1, dep == 7, (hi >> 19) & 1, (hi >> 11) & 1
    };
    uint8_t check[8];
    if (sgx544_phas_encode(&candidate, check, sizeof(check)) ||
        memcmp(src, check, 8))
        return SGX544_INVALID_LAYOUT;
    *op = candidate;
    return SGX544_OK;
}

static int parse(char *line, struct sgx544_phas *op)
{
    uint32_t *fields[] = { &op->target, &op->amount, &op->dep, &op->bit13,
                           &op->bit12, &op->last, &op->bit19 };
    if (strncmp(line, "phas", 4))
        return 0;
    char *s = line + 4;
    op->bit11 = !strncmp(s, ".b11", 4);
    if (op->bit11)
        s += 4;
    for (unsigned i = 0; i < 7; ++i) {
        if (*s != ' ' && *s != '\t')
            return 0;
        s += strspn(s, " \t");
        if (*s < '0' || *s > '9')
            return 0;
        errno = 0;
        char *end;
        unsigned long x = strtoul(s, &end, 10);
        if (errno || x > UINT32_MAX)
            return 0;
        *fields[i] = (uint32_t)x;
        s = end;
    }
    return !s[strspn(s, " \t\r\n")];
}

enum sgx544_status
sgx544_phas_translate(FILE *in, FILE *out, int assemble)
{
    if (!in || !out)
        return SGX544_INVALID_ARGUMENT;
    uint8_t code[8];
    struct sgx544_phas op;
    if (assemble) {
        char buf[160];
        for (;;) {
            size_t n = 0;
            int c;
            while ((c = fgetc(in)) != EOF && c != '\n') {
                if (!c || n >= sizeof(buf)-1)
                    return SGX544_INVALID_TEXT;
                buf[n++] = (char)c;
            }
            if (!n && c == EOF)
                break;
            buf[n] = 0;
            if (!parse(buf, &op))
                return SGX544_INVALID_TEXT;
            enum sgx544_status s = sgx544_phas_encode(&op, code, 8);
            if (s)
                return s;
            if (fwrite(code, 1, 8, out) != 8)
                return SGX544_IO_ERROR;
        }
    } else {
        size_t n;
        while ((n = fread(code, 1, 8, in))) {
            enum sgx544_status s = sgx544_phas_decode(code, n, &op);
            if (s)
                return s;
            if (fprintf(out, "phas%s %" PRIu32 " %" PRIu32 " %" PRIu32
                        " %" PRIu32 " %" PRIu32 " %" PRIu32 " %" PRIu32 "\n",
                        op.bit11 ? ".b11" : "", op.target, op.amount, op.dep, op.bit13, op.bit12,
                        op.last, op.bit19) < 0)
                return SGX544_IO_ERROR;
        }
    }
    return ferror(in) || fflush(out) ? SGX544_IO_ERROR : SGX544_OK;
}
