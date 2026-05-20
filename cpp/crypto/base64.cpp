/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/base64.h>
#include <openssl/evp.h>


namespace ion
{

static const uint8_t base64enc_tab[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// base64_encode
ssize_t base64_encode(const uint8_t* in, size_t in_len, uint8_t* out, size_t out_len)
{
    size_t ii, io, rem;
    uint_least32_t v;

    for( io=0,ii=0,v=0,rem=0; ii < in_len; ii++ ) {
        uint8_t ch=in[ii];
        v = (v<<8) | ch;
        rem += 8;
        while( rem >= 6 ) {
            rem-=6;
            if( io >= out_len ) return -1; // truncation is failure
            out[io++]=base64enc_tab[(v>>rem)&63];
        }
    }

    if( rem ) {
        v <<= (6-rem);
        if( io >= out_len ) return -1; // truncation is failure
        out[io++]=base64enc_tab[v&63];
    }

    while( io & 3 ) {
        if( io >= out_len ) return -1; // truncation is failure
        out[io++]='=';
    }

    if( io >= out_len ) 
        return -1; // no room for null terminator

    out[io] = 0;
    return io;
}

// base64_encode
string base64_encode( const uint8_t* in, size_t in_len ) 
{
    const int out_len = base64_encode_size(in_len);
    std::vector<unsigned char> out(out_len + 1);
    const int len = EVP_EncodeBlock(out.data(), in, in_len);
    return string((char*)out.data(), len);
}


} // namespace ion
