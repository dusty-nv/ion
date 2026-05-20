/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_BASE64_H__
#define __ION_BASE64_H__

#include <ion/config.h>


namespace ion
{

/**
 * Encode array as Base64 string for network transmission
 */
string base64_encode(const uint8_t* in, size_t size);

/**
 * Encode input buffer with base64 into the output buffer.
 * @returns the number of bytes written, or -1 on error.
 */
ssize_t base64_encode(const uint8_t* in, size_t in_size, 
                      uint8_t* out, size_t out_size);

/**
 * Compute output size of base64-encoded buffer from input.
 * @note this includes an extra byte for null termination
 */
inline size_t base64_encode_size(size_t size) { 
    return (((size + 2) / 3) * 4) + 1; 
}

} // namespace ion

#endif