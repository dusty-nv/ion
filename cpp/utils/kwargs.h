/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KWARGS_H__
#define __ION_KWARGS_H__

#include <stdarg.h>
#include <cstdarg>
#include <cstring>
#include <utility>

namespace ion
{
    /* Alias for variadic function templates */
    #define kwargs template <typename... Args> inline

    /* Check if a macro function has variadic args */
    #define KWARGS_EMPTY(...) (sizeof(#__VA_ARGS__) == 1)
    #define HAS_KWARGS(...)   (sizeof(#__VA_ARGS__) > 1)

    /* Helper to paste the 0/1 into a selector name */
    #define KWARGS_CAT(a,b) KWARGS_STR(a,b)
    #define KWARGS_STR(a,b) a##b

    /* Selector that dispatches to either the first or second argument depending on bit */
    #define KWARGS_SELECT(bit, on_true, on_false) KWARGS_CAT(KWARGS_SELECT_, bit)(on_true, on_false)
    #define KWARGS_SELECT_1(on_true, on_false) on_true
    #define KWARGS_SELECT_0(on_true, on_false) on_false

    /* user-facing macro: chooses between two expansions at preprocessing time */
    #define KWARGS_FORWARD(on_empty, on_kwargs, ...) \
            KWARGS_SELECT( KWARGS_EMPTY(__VA_ARGS__), on_empty, on_kwargs )

    /* Usage example: expand to either noargs(...) or withargs(...)  

        static inline void print_noargs(const char *fmt) { printf("NOARGS: %s\n", fmt); }
        #define print_withargs(fmt, ...)  printf("WITHARGS: " fmt "\n", ##__VA_ARGS__) 
        #define print(fmt, ...) \
            KWARGS_FORWARD(print_noargs(fmt), print_withargs(fmt, ##__VA_ARGS__), ##__VA_ARGS__)
    */

} // namespace ion

#endif