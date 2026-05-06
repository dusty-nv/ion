/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/base64.h>
#include <openssl/evp.h>


namespace ion
{

// base64_encode (TODO - optimize reallocations)
string base64_encode( const uint8_t* in, size_t in_len ) 
{
    const int out_len = 4 * ((in_len + 2) / 3);
    std::vector<unsigned char> out(out_len + 1);
    const int len = EVP_EncodeBlock(out.data(), in, in_len);
    return string((char*)out.data(), len);
}

} // namespace ion
