/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_HASH_H__
#define __ION_HASH_H__

#include <ion/hash.h>
#include <ion/base64.h>

#include <openssl/md5.h>
#include <openssl/hmac.h>

#include <sstream>
#include <iomanip>


namespace ion
{

// MD5
string md5( string_view content ) 
{
    unsigned char digest[MD5_DIGEST_LENGTH];
    MD5((const unsigned char*)content.data(), content.size(), digest);

    std::ostringstream ss;
    ss << std::uppercase << std::hex << std::setfill('0');

    for (int i = 0; i < MD5_DIGEST_LENGTH; ++i)
        ss << std::setw(2) << static_cast<int>(digest[i]);

    return ss.str();
}

// hmac_sha1 (TODO: change to thread-safe version)
// https://docs.openssl.org/master/man3/HMAC
string hmac_sha1( string_view key, string_view data ) 
{
    uint8_t* result;
    uint32_t len = 0;

    result = HMAC(EVP_sha1(),
                  (const unsigned char*)key.data(), (int)key.size(),
                  (const unsigned char*)data.data(), (int)data.size(),
                  nullptr, &len);
                  
    return ion::base64_encode(result, len);
}

} // namespace ion

#endif