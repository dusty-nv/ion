/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_HASH_H__
#define __ION_HASH_H__

#include <ion/config.h>


namespace ion
{

/**
 * Returns uppercase hex MD5 hash of input string.
 */
string md5( string_view content );

/**
 * Computes the HMAC-SHA1 hash of `data` signed with the provided `key`,
 * and returns it converted to a base64-encoded string.
 */ 
string hmac_sha1( string_view key, string_view data );


} // namespace ion

#endif