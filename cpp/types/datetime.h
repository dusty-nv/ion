/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_DATETIME_H_
#define __ION_DATETIME_H_

#include <ion/config.h>

#include <ctime>
#include <time.h>


namespace ion
{

///////////////////////////////////////////////////////////////////
/// @defgroup time Date/time and clock functions
///////////////////////////////////////////////////////////////////
///@{

constexpr uint64_t NS_PER_SEC = 1000000000ULL;  /** Multiplier for seconds to nanoseconds  (1e+9) */
constexpr uint64_t US_PER_SEC = 1000000ULL;     /** Multiplier for seconds to microseconds (1e+6) */
constexpr uint64_t MS_PER_SEC = 1000ULL;        /** Multiplier for seconds to milliseconds (1e+3) */

constexpr double NS_TO_SEC = 0.000000001;       /** Multiplier for nanoseconds to seconds  (1e-9) */
constexpr double US_TO_SEC = 0.000001;          /** Multiplier for microseconds to seconds (1e-6) */
constexpr double MS_TO_SEC = 0.001;             /** Multiplier for milliseconds to seconds (1e-3) */

constexpr double NS_TO_MS = 0.000001;           /** Multiplier for nanoseconds to milliseconds (1e-6) */
constexpr double NS_TO_US = 0.001;              /** Multiplier for nanoseconds to microseconds (1e-3) */

constexpr const char* ISO8601 = "%Y-%m-%dT%H:%M:%SZ";   /** ISO8601 timestamp format */
constexpr const char* YMD_HMS = "%Y-%m-%d %H:%M:%S";    /** Default timestamp format */


/**
 * Return the current system time in nanoseconds (UTC timezone)
 */
inline uint64_t timestamp();

/**
 * Return the current system time in seconds (UTC timezone)
 */
inline double time_now();

/**
 * Return the current system time as timespec (UTC timezone)
 */
inline void time_now( timespec* time );

/**
 * Return a blank timespec that has been initialized with zeros.
 */
inline timespec time_new();

/**
 * Return a timespec initialized from second/nanosecond components.
 */
inline timespec time_new( time_t seconds, long int nanoseconds );

/**
 * Return a timespec initialized from nanosecond timestamp.
 */
inline timespec time_new( uint64_t nanoseconds );

/**
 * Convert a timespec to 32-bit float (in seconds)
 */
inline float time_float( const timespec& time );

/**
 * Convert a timespec to 64-bit double (in seconds)
 */
inline double time_double( const timespec& time );

/**
 * Fast conversion of timespec into uint64 (in nanoseconds)
 */
inline uint64_t time_int( const timespec& time );

/**
 * Safe conversion of timespec into uint64 with underflow/overflow checks.
 */
inline uint64_t time_int_safe( const timespec& time );

/**
 * Format a text representation of the timestamp.
 */
template<size_t MaxLength=24> 
inline string timefmt( const timespec& time, const char* format=YMD_HMS, bool localize=true);

/**
 * Format a text representation of the timestamp.
 */
template<size_t MaxLength=24> 
inline string timefmt( uint64_t nanoseconds, const char* format=YMD_HMS, bool localize=true);

/**
 * Format a text representation of the timestamp.
 */
template<size_t MaxLength=24> 
inline string timefmt( double seconds, const char* format=YMD_HMS, bool localize=true);

/**
 * Return a string formatted with the current date/time.
 */
template<size_t MaxLength=24> 
inline string timefmt(const char* format=YMD_HMS, bool localize=true);

/**
 * Add two timespecs together to get time + delta.
 */
inline timespec time_add( const timespec& a, const timespec& b );

/**
 * Compare two timestamps.
 *
 * @return 0, if timestamp A equals timestamp B
 *        >0, if timestamp A is greater than timestamp B
 *        <0, if timestamp A is less than timestamp B
 */
inline int time_cmp( const timespec& a, const timespec& b );

/**
 * Find the difference or elapsed time between two timespecs.
 */
inline void time_delta( const timespec& start, const timespec& end, timespec& result );

/**
 * Find the difference or elapsed time between two timespecs.
 */
inline timespec time_delta( const timespec& start, const timespec& end );

/**
 * Calculate the elapsed time between now and the given time (in seconds)
 */
inline double time_elapsed( double start );

/**
 * Calculate the elapsed time between now and the given time (in seconds)
 */
inline uint64_t time_elapsed( uint64_t start );

/**
 * Yield execution of the current thread for a number of seconds.
 */
inline void sleep( double time );

/**
 * Yield execution of the current thread for a specified time.
 */
inline void sleep( const timespec& duration );

/**
 * Yield execution of the current thread for a specified time.
 */
inline void sleep( time_t seconds, long int nanoseconds );

/**
 * Yield execution of the current thread for a number of milliseconds.
 */
inline void sleep_ms( uint64_t milliseconds );

/**
 * Yield execution of the current thread for a number of microseconds.
 */
inline void sleep_us( uint64_t microseconds );

/**
 * Yield execution of the current thread for a number of nanoseconds.
 */
inline void sleep_ns( uint64_t nanoseconds );

/**
 * Reference timestamp of when the process started.
 */
uint64_t apptime_start();

/**
 * Retrieve the elapsed time since the process started (in nanoseconds).
 */
inline uint64_t apptime();

///@}

} // namespace ion

#include <ion/datetime.hpp>	// inline functions

#endif