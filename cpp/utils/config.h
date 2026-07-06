/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CONFIG_H__
#define __ION_CONFIG_H__

#include <stdint.h>
#include <string>
#include <vector>

namespace ion
{
    /**
     * Signed int aliases
     */
    using int8 = int8_t;
    using int16 = int16_t;
    using int32 = int32_t;
    using int64 = int64_t;

    /**
     * Unsigned int aliases
     */
    using uint8 = uint8_t;
    using uint16 = uint16_t;
    using uint32 = uint32_t;
    using uint64 = uint64_t;

    /**
     * Vector/string aliases
     */
    template <typename T> 
    using vector = std::vector<T>;
    using string = std::string;
    using string_view = std::string_view;

    /**
     * SAFE_RELEASE() macro that calls Release() on a pointer
     * to decrease reference count and sets it to NULL.
     */
    #define SAFE_RELEASE(x) \
        if( x != NULL ) {   \
            x->Release();   \
            x = NULL;       \
        }

    /**
     * SAFE_DELETE() macro that checks if a pointer exists
     * before deleting it, and then sets it to NULL.
     */
    #define SAFE_DELETE(x)  \
        if( x != NULL ) {   \
            delete x;       \
            x = NULL;       \
        }

    /**
     * SAFE_FREE() macro that checks if a pointer exists
     * before freeing it, and then sets it to NULL.
     */
    #define SAFE_FREE(x)    \
        if( x != NULL ) {   \
            ::free(x);      \
            x = NULL;       \
        }

    /**
     * min() template with reduced type strictness vs std::min()
     */
    template <typename TA, typename TB>
    inline TA min( const TA a, const TB b ) {
        return (a < b) ? a : b;
    }

    /**
     * max() template with reduced type strictness vs std::max()
     */
    template <typename TA, typename TB>
    inline TA max( const TA a, const TB b ) {
        return (a > b) ? a : b;
    }

} // namespace ion

#endif