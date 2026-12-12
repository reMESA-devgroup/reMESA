// SPDX-License-Identifier: MIT
#include "sgx544/clip.h"
#include <assert.h>
#include "sgx544/phas.h"
#include <string.h>

int main(int argc, char **argv)
{
    struct sgx544_phas phase;
    uint8_t pair[8];
    assert(!sgx544_phas_inline(0xe0000000,0xe0800018,13,&phase));
    assert(!sgx544_phas_encode(&phase,pair,sizeof(pair)));
    assert(sgx544_read_le32(pair)==3 && sgx544_read_le32(pair+4)==0xfa4c0804);
    assert(sgx544_phas_inline(0,0x8000000,0,&phase)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_phas_inline(0,7,0,&phase)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_phas_inline(0,8,1021,&phase)==SGX544_INVALID_ARGUMENT);
    uint8_t v[40] = {[3]=0x40,[23]=0x30,[31]=0x40,[39]=0xc0};
    uint8_t p[240] = {[79]=0xaf,[159]=0xaf,[239]=0xaf};
    if (argc == 2) {
        FILE *f = fopen(argv[1], "rb");
        assert(f && !fseek(f, 0x21040, SEEK_SET));
        assert(fread(v, 1, sizeof(v), f) == sizeof(v));
        assert(!fseek(f, 0x21080, SEEK_SET));
        assert(fread(p, 1, sizeof(p), f) == sizeof(p));
        fclose(f);
    }
    struct sgx544_clip_links links;
    assert(sgx544_clip_decode(v,40,p,240,&links)==SGX544_INVALID_LAYOUT);
    uint8_t orig_v[40], orig_p[240];
    memcpy(orig_v,v,40);
    memcpy(orig_p,p,240);
    for (unsigned n=0;n<40;n++)
        assert(sgx544_clip_relocate(v,n,p,240,0,0,0)==SGX544_TRUNCATED);
    for (unsigned n=0;n<240;n++)
        assert(sgx544_clip_relocate(v,40,p,n,0,0,0)==SGX544_TRUNCATED);
    assert(sgx544_clip_relocate(v,40,p,240,1,0,0)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_clip_relocate(v,40,p,240,0,0,4)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_clip_relocate(v,40,p,240,0,0,0x7fffe0)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_clip_relocate(v,40,p,240,0xffffff80,0,0)==SGX544_INVALID_ARGUMENT);
    assert(!memcmp(v,orig_v,40) && !memcmp(p,orig_p,240));
    assert(!sgx544_clip_relocate(v,40,p,240,0x12340000,0x7800,0xfe001000));
    assert(sgx544_read_le32(v)==0x41234000);
    assert(sgx544_read_le32(v+20)==0x31234005);
    assert(sgx544_read_le32(v+28)==0x4123400a);
    assert(sgx544_read_le32(p+32)==0x0100200e);
    assert(sgx544_read_le32(p+112)==0x0100210e);
    assert(sgx544_read_le32(p+192)==0x0100223e);
    assert(!sgx544_clip_decode(v,40,p,240,&links));
    assert(links.index_va==0x7800 && links.pds_va[2]==0x123400a0);
    assert(links.use_offset[0]==0x1000 && links.use_offset[1]==0x1080 &&
           links.use_offset[2]==0x1118);
    for (unsigned i=0;i<40;i++)
        if (i/4!=0 && i/4!=3 && i/4!=5 && i/4!=7) assert(v[i]==orig_v[i]);
    for (unsigned i=0;i<240;i++)
        if ((i%80)/4!=8) assert(p[i]==orig_p[i]);
    p[112]^=16;
    assert(sgx544_clip_decode(v,40,p,240,&links)==SGX544_INVALID_LAYOUT);
    p[112]^=16;
    v[28]^=1;
    assert(sgx544_clip_decode(v,40,p,240,&links)==SGX544_INVALID_LAYOUT);
    return 0;
}
