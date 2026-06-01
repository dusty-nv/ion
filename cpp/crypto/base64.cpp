/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/base64.h>
#include <openssl/evp.h>


namespace ion
{

static const uint8_t base64chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// base64_encode
#if 1
ssize_t base64_encode(const uint8_t* in, size_t in_len, uint8_t* out, size_t out_len)
{
    size_t ii=0, io=0, rem=0;
    uint_least32_t v=0;

    for( ; ii < in_len; ii++ ) {
        const uint8_t ch=in[ii];
        v = (v<<8) | ch;
        rem += 8;
        while( rem >= 6 ) {
            rem-=6;
            //if( io >= out_len ) return -1; // truncation is failure
            out[io++] = base64chars[(v>>rem) & 63];
        }
    }

    if( rem ) {
        v <<= (6-rem);
        //if( io >= out_len ) return -1; // truncation is failure
        out[io++] = base64chars[v & 63];
    }

    while( io & 3 ) {
        //if( io >= out_len ) return -1; // truncation is failure
        out[io++] = '=';
    }

    if( io >= out_len ) 
        return -1; // no room for null terminator

    out[io] = 0;
    return io;
}
#elif 0
ssize_t base64_encode(const uint8_t* in, size_t in_len, uint8_t* out, size_t out_len)
{
    size_t full_triples = in_len / 3;
    size_t rem = in_len - full_triples * 3;
    size_t needed = full_triples * 4 + (rem ? 4 : 0) + 1; // +1 for null terminator

    if (out_len < needed) return -1;

    const uint8_t *ip = in;
    uint8_t *op = out;

    // Process full 3-byte blocks -> 4 output chars
    for (size_t t = 0; t < full_triples; ++t) {
        uint32_t v = (uint32_t)ip[0] << 16 | (uint32_t)ip[1] << 8 | (uint32_t)ip[2];
        ip += 3;
        op[0] = base64chars[(v >> 18) & 0x3F];
        op[1] = base64chars[(v >> 12) & 0x3F];
        op[2] = base64chars[(v >> 6) & 0x3F];
        op[3] = base64chars[v & 0x3F];
        op += 4;
    }

    // Handle remainder (0,1,2 bytes)
    if (rem == 1) {
        uint32_t v = (uint32_t)ip[0] << 16;
        op[0] = base64chars[(v >> 18) & 0x3F];
        op[1] = base64chars[(v >> 12) & 0x3F];
        op[2] = '=';
        op[3] = '=';
        op += 4;
    } else if (rem == 2) {
        uint32_t v = (uint32_t)ip[0] << 16 | (uint32_t)ip[1] << 8;
        op[0] = base64chars[(v >> 18) & 0x3F];
        op[1] = base64chars[(v >> 12) & 0x3F];
        op[2] = base64chars[(v >> 6) & 0x3F];
        op[3] = '=';
        op += 4;
    }

    *op = 0;
    return (ssize_t)(op - out);
}
#else
// LUT: 4096 entries, each holds two output chars packed into uint16_t (low = first char)
static uint16_t base64_lut12[4096];
static int base64_lut12_init = 0;

static void init_lut12(void)
{
    for (int i = 0; i < 4096; ++i) {
        uint8_t a = (i >> 6) & 0x3F; // high 6 bits (first char)
        uint8_t b = i & 0x3F;        // low 6 bits  (second char)
        base64_lut12[i] = (uint16_t)base64chars[a] | (uint16_t)(base64chars[b] << 8);
    }
    base64_lut12_init = 1;
}

ssize_t base64_encode(const uint8_t* in, size_t in_len, uint8_t* out, size_t out_len)
{
    if( !base64_lut12_init ) 
        init_lut12();

    size_t full_triples = in_len / 3;
    size_t rem = in_len - full_triples * 3;
    size_t needed = full_triples * 4 + (rem ? 4 : 0) + 1;
    if (out_len < needed) return -1;

    const uint8_t *ip = in;
    uint8_t *op = out;

    for (size_t t = 0; t < full_triples; ++t) {
        uint32_t v = (uint32_t)ip[0] << 16 | (uint32_t)ip[1] << 8 | (uint32_t)ip[2];
        ip += 3;

        uint16_t lo = base64_lut12[v & 0xFFF];           /* low 12 bits -> chars 3,4 */
        uint16_t hi = base64_lut12[(v >> 12) & 0xFFF];   /* high 12 bits -> chars 1,2 */

        /* write hi (2 bytes) then lo (2 bytes) */
        op[0] = (uint8_t)(hi & 0xFF);
        op[1] = (uint8_t)((hi >> 8) & 0xFF);
        op[2] = (uint8_t)(lo & 0xFF);
        op[3] = (uint8_t)((lo >> 8) & 0xFF);
        op += 4;
    }

    if (rem == 1) {
        uint32_t v = (uint32_t)ip[0] << 16;
        uint16_t hi = base64_lut12[(v >> 12) & 0xFFF];
        op[0] = (uint8_t)(hi & 0xFF);
        op[1] = (uint8_t)((hi >> 8) & 0xFF);
        op[2] = '=';
        op[3] = '=';
        op += 4;
    } else if (rem == 2) {
        uint32_t v = (uint32_t)ip[0] << 16 | (uint32_t)ip[1] << 8;
        uint16_t hi = base64_lut12[(v >> 12) & 0xFFF];
        uint16_t lo = base64_lut12[v & 0xFFF];
        op[0] = (uint8_t)(hi & 0xFF);
        op[1] = (uint8_t)((hi >> 8) & 0xFF);
        op[2] = (uint8_t)(lo & 0xFF);
        op[3] = '=';
        op += 4;
    }

    *op = 0;
    return (ssize_t)(op - out);
}
#endif

// base64_encode
string base64_encode( const uint8_t* in, size_t in_len ) 
{
    const int out_len = base64_encode_size(in_len);
    std::vector<unsigned char> out(out_len + 1);
    const int len = EVP_EncodeBlock(out.data(), in, in_len);
    return string((char*)out.data(), len);
}


} // namespace ion
