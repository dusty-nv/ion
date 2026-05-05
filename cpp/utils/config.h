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
    using string = std::string;
    using string_view = std::string_view;

    template <typename T>
    using vector = std::vector<T>;
}

#endif