/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_STRING_H__
#define __ION_STRING_H__

#include <ion/config.h>


namespace ion
{

/**
 * Split the provided string by delimiter character `delim`,
 * If keep_empty is false (default), empty tokens are omitted.
 * Returns a list of the tokens split from left to right.
 */
inline vector<string> split( string_view str, char delim, bool keep_empty=false );

/**
 * Remove leading whitespace from the beginning of a string.
 * This is performed in-place, and the same reference is returned.
 */
inline string& ltrim( string& str );

/**
 * Remove trailing whitespace from the end of a string.
 * This is performed in-place, and the same reference is returned.
 */
inline string& rtrim( string& str );

/**
 * Strip whitespace from the beginning and end of a string.
 * This is performed in-place, and the same reference is returned.
 */
inline string& trim( string& str );

} // namespace ion

#include <ion/string.hpp>

#endif