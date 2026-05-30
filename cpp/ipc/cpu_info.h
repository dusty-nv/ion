/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CPU_INFO_H__
#define __ION_CPU_INFO_H__

#include <ion/config.h>


namespace ion
{

/**
 * Returns the number of logical CPU cores available to the process.
 */
uint cpu_cores();

/**
 * Returns true if the system supports AVX2 vector intrinsics.
 */
bool cpu_has_avx2();

/**
 * Returns true if the system supports SSE2 vector intrinsics.
 */
bool cpu_has_sse2();

/**
 * Log CPU info to the terminal (by default with level LOG_INFO)
 */
void cpu_print_info();

} // namespace ion

#endif
