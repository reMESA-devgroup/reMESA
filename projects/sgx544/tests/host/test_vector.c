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

    uint32_t word_a=0x01234567u, word_b=0x76543210u;
    assert(!sgx544_vec_encode_unused_source(1,&word_a,&word_b));
    assert(word_a==(0x01234567u|0x80000000u));
    assert(word_b==(0x76543210u|0x00020000u));
    assert(!sgx544_vec_encode_unused_source(2,&word_a,&word_b));
    assert(word_a==(0x81234567u|0x20000000u));
    assert(word_b==(0x76563210u|0x00010000u));
    uint32_t old_a=word_a, old_b=word_b;
    assert(sgx544_vec_encode_unused_source(0,&word_a,&word_b)==SGX544_INVALID_LAYOUT);
    assert(sgx544_vec_encode_unused_source(3,&word_a,&word_b)==SGX544_INVALID_LAYOUT);
    assert(word_a==old_a && word_b==old_b);
    assert(sgx544_vec_encode_unused_source(1,NULL,&word_b)==SGX544_INVALID_ARGUMENT);

    uint32_t swizzle_a=0x00000123u, swizzle_b=0x40000001u;
    assert(!sgx544_vec_swizzle_insert_raw(0,5,0,0,&swizzle_a,&swizzle_b));
    assert(swizzle_a==0x00000123u && swizzle_b==0x40000141u);
    swizzle_a=0x00000123u; swizzle_b=0x40000001u;
    assert(!sgx544_vec_swizzle_insert_raw(1,10,1,1,&swizzle_a,&swizzle_b));
    assert(swizzle_a==0x00000123u && swizzle_b==0x40100029u);
    swizzle_a=0x00000123u; swizzle_b=0x40000001u;
    assert(!sgx544_vec_swizzle_insert_raw(3,3,1,0,&swizzle_a,&swizzle_b));
    assert(swizzle_a==0x00008123u && swizzle_b==0x40030001u);
    old_a=swizzle_a; old_b=swizzle_b;
    assert(sgx544_vec_swizzle_insert_raw(0,5,1,0,&swizzle_a,&swizzle_b)==SGX544_INVALID_LAYOUT);
    assert(sgx544_vec_swizzle_insert_raw(3,3,1,1,&swizzle_a,&swizzle_b)==SGX544_INVALID_LAYOUT);
    assert(sgx544_vec_swizzle_insert_raw(2,3,0,0,&swizzle_a,&swizzle_b)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_swizzle_insert_raw(1,16,0,0,&swizzle_a,&swizzle_b)==SGX544_INVALID_LAYOUT);
    assert(swizzle_a==old_a && swizzle_b==old_b);

    static const uint32_t type_codes[3][8] = {
        {0x000,0x21a,0x492,0x6db,0x688,0x611,0x6c8,0x249},
        {0x000,0x249,0x492,0x6db,0x688,0x448,0x6c9,0x68b},
        {0x000,0x249,0x492,0x6db,0x688,0x6d0,0x440,0x488}
    };
    struct sgx544_mad_raw_type_codes type_fields, decoded_types;
    for (unsigned selector=0; selector<8; ++selector) {
        for (unsigned field=0; field<3; ++field)
            type_fields.value[field]=type_codes[field][selector];
        uint32_t initial_low=0xa5a55a5au & ~0x003c0000u;
        uint32_t initial_high=0x5a5aa5a5u & ~0x0020f000u;
        sgx544_write_le32(p,initial_low);
        sgx544_write_le32(p+4,initial_high);
        assert(!sgx544_mad_type_fields_insert(p,8,&type_fields));
        assert(sgx544_read_le32(p)==(initial_low | ((selector&3u)<<18) | ((selector&3u)<<20)));
        assert(sgx544_read_le32(p+4)==(initial_high | ((selector>>2)<<21) |
               ((selector>>2)<<12) | (selector<<13)));
        assert(!sgx544_mad_type_fields_extract(p,8,&decoded_types));
        assert(!memcmp(&type_fields,&decoded_types,sizeof(type_fields)));
    }
    type_fields.value[0]=type_codes[0][0];
    type_fields.value[1]=type_codes[1][0];
    type_fields.value[2]=0xdeadbeefu;
    sgx544_write_le32(p,0x12345678u);
    sgx544_write_le32(p+4,0x9abcdef0u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_mad_type_fields_insert(p,8,&type_fields)==SGX544_UNKNOWN_ENCODING);
    assert(!memcmp(old,bytes,sizeof(old)));
    assert(sgx544_mad_type_fields_insert(p,7,&type_fields)==SGX544_TRUNCATED);
    assert(!memcmp(old,bytes,sizeof(old)));
    assert(sgx544_mad_type_fields_insert(NULL,8,&type_fields)==SGX544_INVALID_ARGUMENT);

    static const unsigned raw_modes[4]={0,1,3,7};
    static const unsigned mode_fields[4]={0,1,2,3};
    for (unsigned i=0; i<4; ++i) {
        uint32_t initial_low=0x2468ace0u;
        uint32_t initial_high=0xa5a5f5a5u;
        sgx544_write_le32(p,initial_low);
        sgx544_write_le32(p+4,initial_high);
        uint32_t flags=(raw_modes[i]<<13)|1u|4u|8u;
        assert(!sgx544_vec4_mad_header_insert(p,8,0x116,flags));
        uint32_t expected=(initial_high&~0x07900800u)|0x00800000u|
            0x00100000u|0x00000800u|(mode_fields[i]<<24);
        assert(sgx544_read_le32(p)==initial_low);
        assert(sgx544_read_le32(p+4)==expected);
        assert(!sgx544_vec4_mad_header_insert(p,8,0x120,flags));
        assert(sgx544_read_le32(p+4)==(expected|0x04000000u));
    }
    sgx544_write_le32(p,0x12345678u);
    sgx544_write_le32(p+4,0x9abcdef0u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_vec4_mad_header_insert(p,8,0x117,0)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec4_mad_header_insert(p,8,0x116,2u<<13)==SGX544_UNKNOWN_ENCODING);
    assert(!memcmp(old,bytes,sizeof(old)));
    assert(sgx544_vec4_mad_header_insert(p,7,0x116,0)==SGX544_TRUNCATED);
    assert(sgx544_vec4_mad_header_insert(NULL,8,0x116,0)==SGX544_INVALID_ARGUMENT);

    for (uint32_t flags=0; flags<4; ++flags)
        for (uint32_t field_80=0; field_80<4; ++field_80)
            for (uint32_t field_58=0; field_58<4; ++field_58) {
                uint32_t low=0x13579bdfu, high=0xa5a5a5a5u;
                sgx544_write_le32(p,low);
                sgx544_write_le32(p+4,high);
                assert(!sgx544_mad_raw_modifier_fields_insert(p,8,flags,field_80,field_58));
                uint32_t expected=(high&~0x00040078u)|(field_80<<3)|
                    (((field_58^(flags&1u))&3u)<<5)|((flags&2u)?0x00040000u:0);
                assert(sgx544_read_le32(p)==low);
                assert(sgx544_read_le32(p+4)==expected);
            }
    sgx544_write_le32(p,0x12345678u);
    sgx544_write_le32(p+4,0x9abcdef0u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_mad_raw_modifier_fields_insert(p,7,0,0,0)==SGX544_TRUNCATED);
    assert(sgx544_mad_raw_modifier_fields_insert(NULL,8,0,0,0)==SGX544_INVALID_ARGUMENT);
    assert(!memcmp(old,bytes,sizeof(old)));

    static const unsigned mov_full_map[8]={0,1,2,5,6,3,4,7};
    uint32_t mov_decoded=UINT32_MAX;
    for (unsigned input=0; input<16; ++input) {
        uint32_t low=0x89abcdefu, high=0xa5a5f5a5u;
        sgx544_write_le32(p,low);
        sgx544_write_le32(p+4,high);
        enum sgx544_status full_status=sgx544_vec_mov_mode_selector_insert(
            p,8,input<<13,0);
        if (input<8) {
            assert(full_status==SGX544_OK);
            assert(sgx544_read_le32(p+4)==((high&~0x07000000u)|
                   (mov_full_map[input]<<24)));
            assert(!sgx544_vec_mov_mode_selector_extract(p,8,0,&mov_decoded));
            assert(mov_decoded==input);
        } else {
            assert(full_status==SGX544_UNKNOWN_ENCODING);
            assert(sgx544_read_le32(p)==low && sgx544_read_le32(p+4)==high);
        }
        sgx544_write_le32(p+4,high);
        enum sgx544_status short_status=sgx544_vec_mov_mode_selector_insert(
            p,8,input<<13,1);
        if (input<4) {
            assert(short_status==SGX544_OK);
            assert(sgx544_read_le32(p+4)==((high&~0x07000000u)|(input<<24)));
            assert(!sgx544_vec_mov_mode_selector_extract(p,8,1,&mov_decoded));
            assert(mov_decoded==input);
        } else {
            assert(short_status==SGX544_UNKNOWN_ENCODING);
            assert(sgx544_read_le32(p)==low && sgx544_read_le32(p+4)==high);
        }
    }
    sgx544_write_le32(p,0x89abcdefu);
    sgx544_write_le32(p+4,0xa5a5f5a5u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_vec_mov_mode_selector_insert(p,7,0,0)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_mode_selector_insert(NULL,8,0,0)==SGX544_INVALID_ARGUMENT);
    assert(!memcmp(old,bytes,sizeof(old)));
    uint8_t invalid_mode[8]={0};
    sgx544_write_le32(invalid_mode+4,0x04000000u);
    mov_decoded=0xdeadbeefu;
    assert(sgx544_vec_mov_mode_selector_extract(invalid_mode,8,1,&mov_decoded)==SGX544_UNKNOWN_ENCODING);
    assert(mov_decoded==0xdeadbeefu);
    assert(sgx544_vec_mov_mode_selector_extract(invalid_mode,7,0,&mov_decoded)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_mode_selector_extract(NULL,8,0,&mov_decoded)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_vec_mov_mode_selector_extract(invalid_mode,8,0,NULL)==SGX544_INVALID_ARGUMENT);

    static const uint32_t mov_opcodes[3]={0x113,0x114,0x115};
    static const uint32_t mov_opcode_fields[3]={0,0x4000,0x8000};
    for (unsigned i=0; i<3; ++i) {
        sgx544_write_le32(p,0x13579bdfu);
        sgx544_write_le32(p+4,0xa5a5ffffu);
        assert(!sgx544_vec_mov_opcode_field_insert(p,8,mov_opcodes[i]));
        assert(sgx544_read_le32(p)==0x13579bdfu);
        assert(sgx544_read_le32(p+4)==((0xa5a5ffffu&~0xc000u)|mov_opcode_fields[i]));
        assert(!sgx544_vec_mov_opcode_field_extract(p,8,&mov_decoded));
        assert(mov_decoded==mov_opcodes[i]);
    }
    sgx544_write_le32(p,0x89abcdefu);
    sgx544_write_le32(p+4,0xa5a5f5a5u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_vec_mov_opcode_field_insert(p,8,0x116)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_mov_opcode_field_insert(p,7,0x113)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_opcode_field_insert(NULL,8,0x113)==SGX544_INVALID_ARGUMENT);
    mov_decoded=0xdeadbeefu;
    uint8_t invalid_opcode[8]={0};
    sgx544_write_le32(invalid_opcode+4,0xc000u);
    assert(sgx544_vec_mov_opcode_field_extract(invalid_opcode,8,&mov_decoded)==SGX544_UNKNOWN_ENCODING);
    assert(mov_decoded==0xdeadbeefu);
    assert(sgx544_vec_mov_opcode_field_extract(invalid_opcode,7,&mov_decoded)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_opcode_field_extract(NULL,8,&mov_decoded)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_vec_mov_opcode_field_extract(invalid_opcode,8,NULL)==SGX544_INVALID_ARGUMENT);
    assert(!memcmp(old,bytes,sizeof(old)));

    static const uint32_t mov_raw_types[16]={
        0x000,0x208,0x240,0x249,0x440,0x488,0x411,0x492,
        0x688,0x4c8,0x642,0x69a,0x6d1,0x6d0,0x6db,0xa88
    };
    static const uint32_t mov_type_fields[16]={
        0x00,0x40,0x68,0x08,0x38,0x30,0x60,0x10,
        0x20,0x48,0x50,0x58,0x28,0x70,0x18,0x78
    };
    for (unsigned i=0; i<16; ++i) {
        sgx544_write_le32(p,0x13579bdfu);
        sgx544_write_le32(p+4,0xa5a5f5a5u);
        assert(!sgx544_vec_mov_raw_type_field_insert(p,8,mov_raw_types[i],1));
        assert(sgx544_read_le32(p)==0x13579bdfu);
        assert(sgx544_read_le32(p+4)==((0xa5a5f5a5u&~0x78u)|mov_type_fields[i]));
        assert(!sgx544_vec_mov_raw_type_field_extract(p,8,1,&mov_decoded));
        assert(mov_decoded==mov_raw_types[i]);
    }
    sgx544_write_le32(p,0x13579bdfu);
    sgx544_write_le32(p+4,0xa5a5f5a5u);
    assert(!sgx544_vec_mov_raw_type_field_insert(p,8,0x688,0));
    assert(sgx544_read_le32(p+4)==((0xa5a5f5a5u&~0x78u)|0x20u));
    assert(!sgx544_vec_mov_raw_type_field_extract(p,8,0,&mov_decoded));
    assert(mov_decoded==0x688);
    sgx544_write_le32(p,0x13579bdfu);
    sgx544_write_le32(p+4,0xa5a5f5a5u);
    memcpy(old,bytes,sizeof(old));
    assert(sgx544_vec_mov_raw_type_field_insert(p,8,0x249,0)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_mov_raw_type_field_insert(p,8,0xffff,1)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_mov_raw_type_field_insert(p,8,0x688,2)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_vec_mov_raw_type_field_insert(p,7,0x688,1)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_raw_type_field_insert(NULL,8,0x688,1)==SGX544_INVALID_ARGUMENT);
    mov_decoded=0xdeadbeefu;
    assert(sgx544_vec_mov_raw_type_field_extract(p,8,2,&mov_decoded)==SGX544_INVALID_ARGUMENT);
    assert(mov_decoded==0xdeadbeefu);
    uint8_t invalid_type[8]={0};
    sgx544_write_le32(invalid_type+4,0x08u);
    assert(sgx544_vec_mov_raw_type_field_extract(invalid_type,8,0,&mov_decoded)==SGX544_UNKNOWN_ENCODING);
    assert(mov_decoded==0xdeadbeefu);
    assert(sgx544_vec_mov_raw_type_field_extract(p,7,1,&mov_decoded)==SGX544_TRUNCATED);
    assert(sgx544_vec_mov_raw_type_field_extract(NULL,8,1,&mov_decoded)==SGX544_INVALID_ARGUMENT);
    assert(sgx544_vec_mov_raw_type_field_extract(p,8,1,NULL)==SGX544_INVALID_ARGUMENT);
    assert(!memcmp(old,bytes,sizeof(old)));

    static const uint32_t selector_types[3]={0,1,2};
    static const uint32_t selector_codes[3]={0,1,2};
    uint32_t selector_code=0xdeadbeefu;
    for (unsigned i=0; i<3; ++i) {
        assert(sgx544_vec_operand_selector_code_raw(
            selector_types[i],0,0,&selector_code)==SGX544_OK);
        assert(selector_code==selector_codes[i]);
    }
    selector_code=0xdeadbeefu;
    assert(sgx544_vec_operand_selector_code_raw(4,0,0,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(selector_code==0xdeadbeefu);
    assert(sgx544_vec_operand_selector_code_raw(5,0,0,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(4,0,1,&selector_code)==SGX544_OK);
    assert(selector_code==2u);
    assert(sgx544_vec_operand_selector_code_raw(5,0,1,&selector_code)==SGX544_OK);
    assert(selector_code==1u);
    assert(sgx544_vec_operand_selector_code_raw(3,0,1,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(6,0,1,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(7,0,1,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(8,0,1,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(1,1,0,&selector_code)==SGX544_UNKNOWN_ENCODING);
    assert(sgx544_vec_operand_selector_code_raw(1,0,0,NULL)==SGX544_INVALID_ARGUMENT);

    for (unsigned slot=2; slot<=3; ++slot)
        for (uint32_t code=0; code<=3; ++code)
            for (unsigned has_aux=0; has_aux<=1; ++has_aux) {
                uint32_t selector_word=0xa5a5a5a5u;
                uint32_t auxiliary_word=0x5a5a5a5au;
                uint32_t shift=slot==2 ? 30u : 28u;
                assert(sgx544_vec_operand_extension_fields_insert_raw(
                    slot,code,has_aux,0x00030100u,
                    &selector_word,&auxiliary_word)==SGX544_OK);
                assert(selector_word==(0xa5a5a5a5u|(code<<shift)));
                assert(auxiliary_word==(has_aux ? 0x5a5b5b5au : 0x5a5a5a5au));
            }
    {
        uint32_t selector_word=0x12345678u, auxiliary_word=0xabcdef01u;
        uint32_t old_selector=selector_word, old_auxiliary=auxiliary_word;
        assert(sgx544_vec_operand_extension_fields_insert_raw(
            1,0,0,0,&selector_word,&auxiliary_word)==SGX544_UNKNOWN_ENCODING);
        assert(sgx544_vec_operand_extension_fields_insert_raw(
            2,4,0,0,&selector_word,&auxiliary_word)==SGX544_UNKNOWN_ENCODING);
        assert(sgx544_vec_operand_extension_fields_insert_raw(
            2,0,2,0,&selector_word,&auxiliary_word)==SGX544_INVALID_ARGUMENT);
        assert(sgx544_vec_operand_extension_fields_insert_raw(
            2,0,0,0,&selector_word,NULL)==SGX544_INVALID_ARGUMENT);
        assert(selector_word==old_selector && auxiliary_word==old_auxiliary);
    }
    return 0;
}
