/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_DATETIME_HPP_
#define __ION_DATETIME_HPP_

#include <ion/datetime.h>
#include <string.h>

namespace ion
{

// timestamp
inline uint64_t timestamp()									    	
{ 
    timespec t; 
    time_now(&t); 
    return time_int(t); 
}

// get_time
inline double get_time()				    			            
{ 
    return time_now(); 
} 

// time_now
inline void time_now( timespec* time )				    			
{ 
    /*time->tv_sec=0; time->tv_nsec=0;*/ 
    clock_gettime(CLOCK_REALTIME, time); 
} 

// time_now
inline double time_now()				    			            
{ 
    timespec t; 
    time_now(&t); 
    return time_double(t); 
} 

// time_new
inline timespec time_new()									    	
{ 
    timespec t; 
    t.tv_sec = 0; 
    t.tv_nsec = 0; 
    return t; 
}

// time_new
inline timespec time_new( time_t seconds, long int nanoseconds )	
{ 
    timespec t; 
    t.tv_sec = seconds; 
    t.tv_nsec = nanoseconds; 
    return t; 
}

// time_new
inline timespec time_new( uint64_t nanoseconds )					
{ 
    const uint64_t sec = nanoseconds / NS_PER_SEC; 
    return time_new(sec, nanoseconds - sec * NS_PER_SEC); 
}

// time_float
inline float time_float( const timespec& time ) { 
    return float(time.tv_sec) + time.tv_nsec * 0.000000001f; 
}

// time_double
inline double time_double( const timespec& time ) { 
    return double(time.tv_sec) + time.tv_nsec * NS_TO_SEC; 
}

// time_double
inline void time_double( timespec& time, double seconds ) {
    time.tv_sec = seconds;
    time.tv_nsec = (seconds - time.tv_sec) * NS_PER_SEC;
}

// time_double
inline timespec time_double( double seconds ) {
    timespec t; 
    time_double(t, seconds);
    return t;
}

// time_int
inline uint64_t time_int( const timespec& time ) { 
    return time.tv_sec * NS_PER_SEC + time.tv_nsec; 
}

// time_int_safe
inline uint64_t time_int_safe( const timespec& time ) 
{
    if( time.tv_sec < 0 ) 
        return 0;  // negative times <1970 not representable

    if( time.tv_nsec < 0 || time.tv_nsec >= NS_PER_SEC ) 
        return 0;

    // check overflow: tv_sec <= floor((UINT64_MAX - tv_nsec) / NS_PER_SEC)
    const uint64_t sec = (uint64_t)time.tv_sec;
    const uint64_t nsec = (uint64_t)time.tv_nsec;
    const uint64_t max_sec = (UINT64_MAX - nsec) / NS_PER_SEC;

    if( sec > max_sec ) 
        return 0;  // would overflow

    return sec * NS_PER_SEC + nsec;
}

// time_add
inline timespec time_add( const timespec& a, const timespec& b )	
{ 
	timespec t; 
	t.tv_sec=a.tv_sec+b.tv_sec; 
	t.tv_nsec=a.tv_nsec+b.tv_nsec;

	const time_t sec=t.tv_nsec/NS_PER_SEC; 
	t.tv_sec+=sec; 
	t.tv_nsec-=sec*NS_PER_SEC; 

	return t; 
}

// time_cmp
inline int time_cmp( const timespec& a, const timespec& b )
{
	if( a.tv_sec < b.tv_sec )
		return -1;
	else if( a.tv_sec > b.tv_sec )
		return 1;
	else
	{
		if( a.tv_nsec < b.tv_nsec )
			return -1;
		else if( a.tv_nsec > b.tv_nsec )
			return 1;
		else
			return 0;
	}
}

// time_delta
inline void time_delta( const timespec& start, const timespec& end, timespec& result )
{
	if( (end.tv_nsec-start.tv_nsec) < 0 ) {
		result.tv_sec = end.tv_sec-start.tv_sec-1;
		result.tv_nsec = NS_PER_SEC+end.tv_nsec-start.tv_nsec;
	} else {
		result.tv_sec = end.tv_sec-start.tv_sec;
		result.tv_nsec = end.tv_nsec-start.tv_nsec;
	}
}

// time_delta
inline timespec time_delta( const timespec& start, const timespec& end )
{
	timespec result;
	time_delta(start, end, result);
	return result;
}

// timefmt
inline void timefmt( char* str, uint len, uint64_t nanoseconds, string_view format, bool localize ){
    timefmt(str, len, time_new(nanoseconds), format, localize);
}

// timefmt
inline void timefmt( char* str, uint len, double seconds, string_view format, bool localize ) {
    timefmt(str, len, time_double(seconds), format, localize);
}

// timefmt
inline void timefmt( char* str, uint len, const timespec& time, string_view format, bool localize )
{
    struct tm timeinfo;

    if( localize )
        localtime_r(&time.tv_sec, &timeinfo);
    else
        gmtime_r(&time.tv_sec, &timeinfo);

    strftime(str, len, format.data(), &timeinfo);
}

// timefmt
template<size_t MaxLength>
inline string timefmt( const timespec& time, string_view format, bool localize )
{
    char str[MaxLength];
    const auto ms = format.find(".%ms");

    if( ms != format.npos ) {
        char subfmt[MaxLength];
        strcpy(subfmt, format.data()); 
        snprintf(subfmt + ms + 1, 4, "%.03i", (int)(time.tv_nsec / 1000000));
        timefmt(str, sizeof(str), time, subfmt, localize);
    }
    else {
        timefmt(str, sizeof(str), time, format, localize);
    }

    return string(str);
}

// timefmt
template<size_t MaxLength>
inline string timefmt( uint64_t nanoseconds, string_view format, bool localize )
{
    timespec t; 
    t.tv_sec = nanoseconds / NS_PER_SEC; 
    t.tv_nsec = nanoseconds - t.tv_sec * NS_PER_SEC;
    return timefmt<MaxLength>(t, format, localize);
}

// timefmt
template<size_t MaxLength>
inline string timefmt( double seconds, string_view format, bool localize )
{
    timespec t; 
    t.tv_sec = seconds;
    t.tv_nsec = (seconds - t.tv_sec) * NS_PER_SEC;
    return timefmt<MaxLength>(t, format, localize);
}

// timefmt
template<size_t MaxLength>
inline string timefmt( string_view format, bool localize )
{
    timespec t; time_now(&t);
    return timefmt<MaxLength>(t, format, localize);
}

// time_elapsed
inline double time_elapsed( double start )                      { return time_now() - start; }
inline uint64_t time_elapsed( uint64_t start )                  { return timestamp() - start; }

// sleep
inline void sleep( const timespec& duration )                   { nanosleep(&duration, NULL); }
inline void sleep( double time )                                { sleep(time_new(time * NS_PER_SEC)); }

// sleep_ms
inline void sleep_ns( uint64_t nanoseconds )                    { sleep(time_new(nanoseconds)); }
inline void sleep_us( uint64_t microseconds )                   { sleep_ns(microseconds * MS_TO_US); }
inline void sleep_ms( uint64_t milliseconds )                   { sleep_ns(milliseconds * MS_TO_NS); }

// apptime
inline uint64_t apptime()                                       { return timestamp() - apptime_start(); }

} // namespace ion

#endif