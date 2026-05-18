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
     * Common type aliases
     */
    template <typename T> 
    using vector = std::vector<T>;
    using string = std::string;
    using string_view = std::string_view;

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

} // namespace ion

#endif