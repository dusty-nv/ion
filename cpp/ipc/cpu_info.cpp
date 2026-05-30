/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/cpu_info.h>
#include <ion/logging.h>

#include <thread>

#if defined(__GNUC__) || defined(__clang__)
  #if defined(__x86_64__) || defined(__i386__)
    #include <cpuid.h>
	#define HAS_CPU_ID
  #endif
#endif

#ifdef __AVX2__
  #include <immintrin.h>
#endif

#ifdef __SSE2__
  #include <emmintrin.h>
  #include <xmmintrin.h>
#endif


namespace ion
{

static int CPU_HAS_AVX2 = -1;
static int CPU_HAS_SSE2 = -1;

// AVX2 feature test
static inline bool cpu_probe_avx2()
{
#if defined(__AVX2__) && defined(HAS_CPU_ID)
	unsigned int eax, ebx, ecx, edx;
	
	if( !__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx) ) 
		return false;
	
	return (ebx & (1u<<5)) != 0; // AVX2 bit in leaf 7.ebx bit 5
#else
	return 0;
#endif
}

// SSE2 feature test
static inline bool cpu_probe_sse2() 
{
#if defined(__SSE2__) && defined(HAS_CPU_ID)
	unsigned int eax, ebx, ecx, edx;

	if( !__get_cpuid(1, &eax, &ebx, &ecx, &edx) ) 
		return false;

	return (edx & (1u<<26)) != 0; // SSE2 bit in leaf 1.edx bit 26
#else
	return false;
#endif
}

// AVX2
bool cpu_has_avx2() 
{
	if( CPU_HAS_AVX2 < 0 )
		CPU_HAS_AVX2 = cpu_probe_avx2();

	return CPU_HAS_AVX2;
}

// SSE2
bool cpu_has_sse2() 
{
	if( CPU_HAS_SSE2 < 0 )
		CPU_HAS_SSE2 = cpu_probe_sse2();

	return CPU_HAS_SSE2;
}

// CPU cores
uint cpu_cores() 
{
	return std::thread::hardware_concurrency();
}

// print info
void cpu_print_info() 
{
	LogInfo("CPU info:  cores=%u  AVX2=%i  SSE2=%i", 
			cpu_cores(), (int)cpu_has_avx2(), (int)cpu_has_sse2());
}

} // namespace ion

