/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_DATETIME_HPP_
#define __ION_DATETIME_HPP_

#include <ion/datetime.h>

namespace ion
{

inline uint64_t timestamp()									    	
{ 
    timespec t; 
    time_now(&t); 
    return time_int(t); 
}

inline void time_now( timespec* time )				    			
{ 
    /*time->tv_sec=0; time->tv_nsec=0;*/ 
    clock_gettime(CLOCK_REALTIME, time); 
} 

inline double time_now()				    			            
{ 
    timespec t; 
    time_now(&t); 
    return time_double(t); 
} 

inline timespec time_new()									    	
{ 
    timespec t; 
    t.tv_sec = 0; 
    t.tv_nsec = 0; 
    return t; 
}

inline timespec time_new( time_t seconds, long int nanoseconds )	
{ 
    timespec t; 
    t.tv_sec = seconds; 
    t.tv_nsec = nanoseconds; 
    return t; 
}

inline timespec time_new( uint64_t nanoseconds )					
{ 
    const time_t sec = nanoseconds / NS_PER_SEC; 
    return time_new(sec, nanoseconds - sec * NS_PER_SEC); 
}

template<size_t MaxLength>
inline std::string timefmt( const timespec& time, const char* format, bool localize )
{
    char str[MaxLength]; 
    struct tm timeinfo;

    const size_t len = strftime(
        str, sizeof(str), format, 
        localize ? localtime_r(&time.tv_sec, &timeinfo) : 
                   gmtime_r(&time.tv_sec, &timeinfo)
    );

    return std::string(str);
}

template<size_t MaxLength>
inline std::string timefmt( uint64_t nanoseconds, const char* format, bool localize )
{
    timespec t; t.tv_sec = nanoseconds / NS_PER_SEC;
    return timefmt<MaxLength>(t, format, localize);
}

template<size_t MaxLength>
inline std::string timefmt( double seconds, const char* format, bool localize )
{
    timespec t; t.tv_sec = seconds;
    return timefmt<MaxLength>(t, format, localize);
}

template<size_t MaxLength>
inline std::string timefmt( const char* format, bool localize )
{
    timespec t; time_now(&t);
    return timefmt<MaxLength>(t, format, localize);
}

inline float time_float( const timespec& time )                     
{ 
    return float(time.tv_sec) + time.tv_nsec * 0.000000001f; 
}

inline double time_double( const timespec& time )                   
{ 
    return double(time.tv_sec) + time.tv_nsec * NS_TO_SEC; 
}

inline uint64_t time_int( const timespec& time )					
{ 
    return time.tv_sec * NS_PER_SEC + time.tv_nsec; 
}

inline uint64_t time_int_safe( const timespec& time ) 
{
    if( time.tv_sec < 0 ) 
        return 0;  // negative times <1970 not representable

    if( time.tv_nsec < 0 || time.tv_nsec >= 1000000000L ) 
        return 0;

    // check overflow: tv_sec <= floor((UINT64_MAX - tv_nsec) / NS_PER_SEC)
    const uint64_t sec = (uint64_t)time.tv_sec;
    const uint64_t nsec = (uint64_t)time.tv_nsec;
    const uint64_t max_sec = (UINT64_MAX - nsec) / NS_PER_SEC;

    if( sec > max_sec ) 
        return 0;  // would overflow

    return sec * NS_PER_SEC + nsec;
}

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

inline timespec time_delta( const timespec& start, const timespec& end )
{
	timespec result;
	time_delta(start, end, result);
	return result;
}

inline double time_elapsed( double start )                      { return time_now() - start; }
inline uint64_t time_elapsed( uint64_t start )                  { return timestamp() - start; }

inline void sleep( const timespec& duration )                   { nanosleep(&duration, NULL); }
inline void sleep( time_t seconds, long int nanoseconds )       { sleep(time_new(seconds,nanoseconds)); } 
inline void sleep_ms( uint64_t milliseconds )                   { sleep(0, milliseconds * 1000000); }
inline void sleep_us( uint64_t microseconds )                   { sleep(0, microseconds * 1000); }
inline void sleep_ns( uint64_t nanoseconds )                    { sleep(0, nanoseconds); }

inline uint64_t apptime()                                       { return timestamp() - apptime_start(); }

} // namespace ion

#endif