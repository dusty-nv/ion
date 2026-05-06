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
string base64_encode( const uint8_t* in, size_t size );


} // namespace ion


#endif