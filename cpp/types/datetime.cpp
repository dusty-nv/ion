/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
 
#include <ion/datetime.h>

namespace ion
{

// reference timestamp of when the process started
const uint64_t __apptime_start__ = timestamp();

uint64_t apptime_start()
{
    return __apptime_start__;
}

} // namespace ion
