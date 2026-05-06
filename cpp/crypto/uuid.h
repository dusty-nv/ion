/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_UUID_H__
#define __ION_UUID_H__

#include <ion/config.h>


namespace ion
{

/**
 * Parse a namespace UUID string into 16 bytes (expects canonical form)
 */
bool uuid_parse( const string& uuid, unsigned char out[16] );

/**
 * Format 16 bytes to canonical UUID string
 */
string uuid_string( const unsigned char b[16] );

/**
 * Generate UUID v1 (timestamp + MAC) as a 36-char lowercase hex string.
 */
string uuid1();

/**
 * Generate UUID v4 (random) as 32-char lowercase hex string.
 */
string uuid4();

/**
 * Generate UUID v5 (SHA hash from namespace UUID string and name)
 */
string uuid5( const string& namespace_uuid, const string& name );

/**
 * Generate UUID v5 of a URL using the RFC 4122 namespace for URLs
 */
inline string uuid5_url( const string& name )
{
    return uuid5("6ba7b811-9dad-11d1-80b4-00c04fd430c8", name);
}

/**
 * Generate UUID v5 of a domain name using the RFC 4122 namespace for domains.
 */
inline string uuid5_domain( const string& name )
{
    return uuid5("6ba7b810-9dad-11d1-80b4-00c04fd430c8", name);
}

} // namespace ion


#endif