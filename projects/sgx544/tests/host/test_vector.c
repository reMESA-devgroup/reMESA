// SPDX-License-Identifier: MIT
#include "sgx544/vector.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    uint8_t bytes[9], old[9];
    uint8_t *p = bytes+1;
    unsigned result = 99;
    for (int site=0; site<2; ++site)
        for (int mode=0; mode<4; ++mode)
            for (unsigned mask=0; mask<16; ++mask) {
                memset(bytes,0xff,sizeof(bytes));
                memcpy(old,bytes,sizeof(old));
                int ok = mode==0 || (mode==1 && mask<4) ||
                    (mode==2 && ((mask ^ (mask>>1)) & 5)==0) || (mode==3 && mask==15);
                enum sgx544_status s=sgx544_vec_set_mask(p,8,site,mode,mask);
                if (!ok) {
                    assert(s==SGX544_INVALID_LAYOUT && !memcmp(old,bytes,9));
                    continue;
                }
                unsigned f=mode==2 ? mask & 5 : mask;
                assert(!s && bytes[0]==255);
                assert(sgx544_read_le32(p)==(site ? 0xf0ffffffu|(f<<24) : UINT32_MAX));
                assert(sgx544_read_le32(p+4)==(site ? UINT32_MAX : 0xfffff87fu|(f<<7)));
                assert(!sgx544_vec_get_mask(p,8,site,mode,&result) && result==mask);
            }
    assert(sgx544_vec_get_mask(p,8,0,2,&result)==SGX544_INVALID_LAYOUT);
    assert(sgx544_vec_set_mask(p,7,0,0,0)==SGX544_TRUNCATED);
    assert(sgx544_vec_set_mask(p,8,2,0,0)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_vec_set_mask(p,8,0,4,0)==SGX544_INVALID_ARGUMENT);
    struct sgx544_mad_operands a = {{1,2,3,4}, {5,1,6,3}}, decoded;
    memset(p,0,8);
    assert(!sgx544_vec_set_mask(p,8,SGX544_VEC_MAD,SGX544_VEC_F16_PAIRS,15));
    assert(!sgx544_mad_insert(p,8,&a));
    assert(sgx544_read_le32(p)==0xb04020c4u);
    assert(sgx544_read_le32(p+4)==0xa0285u);
    assert(!sgx544_mad_extract(p,8,&decoded));
    assert(!memcmp(a.number,decoded.number,4) && !memcmp(a.bank,decoded.bank,4));
    memcpy(old,bytes,9);
    a.bank[1]=2;
    assert(sgx544_mad_insert(p,8,&a)==SGX544_INVALID_LAYOUT);
    a.bank[1]=1;
    a.number[3]=64;
    assert(sgx544_mad_insert(p,8,&a)==SGX544_INVALID_LAYOUT);
    assert(!memcmp(old,bytes,9));
    assert(sgx544_mad_extract(p,7,&decoded)==SGX544_TRUNCATED);
    memset(p,255,8);
    memset(&a,0,sizeof(a));
    assert(!sgx544_mad_insert(p,8,&a));
    assert(sgx544_read_le32(p)==0x003c0000u);
    assert(sgx544_read_le32(p+4)==0xfff4fff8u);
    return 0;
}
