/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/datetime.h>
#include <cstring>


namespace ion
{

//-----------------------------------------------------------------------------
// Process startup time
//-----------------------------------------------------------------------------
const uint64_t __apptime_start__ = timestamp();

uint64_t apptime_start()
{
    return __apptime_start__;
}

//-----------------------------------------------------------------------------
// Date/time parsing
//-----------------------------------------------------------------------------
static const char* time_formats[] = {
    "%Y-%m-%d %H:%M:%S",     // 2020-03-04 12:30:45
    "%Y-%m-%d %H:%M",        // 2020-03-04 12:30
    "%Y-%m-%d",              // 2020-03-04
    "%d %b %Y %H:%M:%S",     // 04 Mar 2020 12:30:45
    "%d %b %Y %H:%M",        // 04 Mar 2020 12:30
    "%d %b %Y",              // 04 Mar 2020
    "%b %d %Y %H:%M:%S",     // Mar 04 2020 12:30:45
    "%b %d %Y %H:%M",        // Mar 04 2020 12:30
    "%m/%d/%Y %H:%M:%S",     // 03/04/2020 12:30:45
    "%m/%d/%Y %H:%M",        // 03/04/2020 12:30
    "%m/%d/%Y",              // 03/04/2020
    "%Y%m%dT%H%M%S",         // 20200304T123045
    "%a, %d %b %Y %H:%M:%S", // Mon, 04 Mar 2020 12:30:45 (RFC2822-like)
    "%Y",                    // year only
    NULL
};

// ISO8601/RFC3339 parser
static bool time_parse_iso8601(const char *s, timespec& ts_out) 
{
    /* 
       Try to parse ISO8601/RFC3339-like strings including fractional seconds and timezone.
       On success returns 0 and sets *tp (seconds) and *nsec (nanoseconds).
       Patterns accepted (examples):

         2020-03-04T12:30:45Z
         2020-03-04 12:30:45+02:00
         20200304T123045Z
         2020-03-04T12:30:45.123456789-0700
    */
    int year=0, mon=0, day=0, hour=0, min=0, sec=0;
    long frac_nsec = 0;
    const char *p = s;

    // Accept YYYY-MM-DD or YYYYMMDD 
    if( sscanf(p, "%4d-%2d-%2d", &year, &mon, &day) == 3 ) {
        p = strchr(p, 'T') ? strchr(p,'T') : strchr(p,' '); // advance p past date
        if(!p) p = s + strlen(s); // no time part
    } else if( sscanf(p, "%4d%2d%2d", &year, &mon, &day) == 3 ) {
        p = strchr(p, 'T') ? strchr(p,'T') : strchr(p,' ');
        if(!p) p = s + strlen(s);
    } else {
        return false;
    }

    if( *p == 'T' || *p == ' ' ) 
    {
        p++; // skip T or space 

        // parse HH:MM:SS
        if( sscanf(p, "%2d:%2d:%2d", &hour, &min, &sec) == 3 ) 
        {
            const char *q = p; // move p forward past HH:MM:SS

            // advance to after seconds digits
            while( *q && !isspace((unsigned char)*q) && *q!='+' && *q!='-' && *q!='Z' && *q!='z' )
                q++;

            // handle fractional seconds if present after '.' immediately following seconds
            const char *dot = strchr(p, '.');

            if( dot && dot < q ) {
                const char *r = dot+1;
                int frac_len = 0;
                frac_nsec = 0;
                while( *r && isdigit((unsigned char)*r) && frac_len < 9 ) {
                    frac_nsec = frac_nsec*10 + (*r - '0');
                    frac_len++;
                    r++;
                }
                while( frac_len < 9 ) { // to nanoseconds (ignore more than 9 digits)
                    frac_nsec *= 10; frac_len++; 
                } 
            }
            p = q;
        } else if( sscanf(p, "%2d%2d%2d", &hour, &min, &sec) == 3 ) {
            // compact time HHMMSS
            p += 6;
        } else {
            return false;
        }
    }

    // timezone  
    char tzsign = 0;  
    int tzh = 0, tzm = 0;
    
    if( *p == 'Z' || *p == 'z' ) {
        tzsign = 0; // UTC
        p++;
    } else if( *p == '+' || *p == '-' ) {
        tzsign = *p;
        if( sscanf(p+1, "%2d:%2d", &tzh, &tzm) >= 1 ) {
            // ok
        } else if( sscanf(p+1, "%2d%2d", &tzh, &tzm) >= 1 ) {
            // ok
        } else {
            return false;
        }
    } else {
        // no timezone => treat as local
        tzsign = 0xff;
    }

    // build tm in UTC (initially)
    struct tm tm = {
        .tm_sec  = sec,
        .tm_min  = min,
        .tm_hour = hour,
        .tm_mday = day,
        .tm_mon  = mon - 1,
        .tm_year = year - 1900
    };

    // convert to time_t in UTC first
    time_t epoch = timegm(&tm);

    if( epoch == (time_t)-1 ) 
        return false;

    // apply timezone offset if present
    if( tzsign == '+' ) {
        epoch -= (tzh * 3600 + tzm * 60);
    } else if( tzsign == '-' ) {
        epoch += (tzh * 3600 + tzm * 60);
    } else if( tzsign == 0xff ) {
        // no tz: treat parsed tm as local time -> convert using mktime/local timezone
        // compute difference between local mktime and UTC timegm result
        struct tm tm_local = tm;
        time_t local_epoch = mktime(&tm_local); // interprets tm as local

        if( local_epoch == (time_t)-1 ) 
            return false;
        
        epoch = local_epoch; // use local
    }

    ts_out.tv_sec = epoch;
    ts_out.tv_nsec = frac_nsec;

    return true;
}

// time_parse
bool time_parse(string_view str, timespec& ts_out)
{
    if( str.empty() )
        return false;

    const char* p = str.data();

    while( isspace((unsigned char)*p) ) 
        p++;

    // bare integer epoch seconds (with optional fractional)
    int all_digits = 1;
    const char* q = p;

    while( *q ) {
        if( !isdigit((unsigned char)*q) && *q != '.' /*&& *q != '-'*/) { 
            all_digits = 0; 
            break; 
        }
        q++;
    }

    // attempt parsing as seconds or seconds.fraction
    if( all_digits ) {
        char *endptr = NULL;
        errno = 0;
        double val = strtod(p, &endptr);
        
        if( errno == 0 && endptr != p ) {
            time_t sec = (time_t)val;
            long nsec = (long)((val - (double)sec) * 1e9);
            if( nsec < 0 ) nsec = 0;
            ts_out.tv_sec = sec;
            ts_out.tv_nsec = nsec;
            return true;
        }
    }

    // try strptime formats, interpret parsed tm as local time by default
    for( const char** fmt = time_formats; *fmt; fmt++ ) {
        struct tm tm = {0};
        char* res = strptime(p, *fmt, &tm);

        if( res ) {
            // Convert tm (local) to time_t
            tm.tm_isdst = -1;
            time_t t = mktime(&tm);

            // if format didn't include year/month/day/time parts, strptime leaves fields 0
            if( t != (time_t)-1 ) {
                ts_out.tv_sec = t;
                ts_out.tv_nsec = 0;
                return true;
            }
        }
    }

    // try ISO8601 custom parser
    if( time_parse_iso8601(p, ts_out) )
        return true;

    // as a last attempt, try parsing RFC2822-ish with timezone parsing using sscanf
    {
        char wkday[16], month_s[16], tzs[16];
        int day=0, year=0, hh=0, mm=0, ss=0;

        if( sscanf(p, "%15[^,], %d %15s %d %d:%d:%d %15s", wkday, &day, month_s, &year, &hh, &mm, &ss, tzs ) >= 7) 
        {
            // map month string to number
            static const char *mons[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            int mon = -1;

            for( int i=0; i<12; i++ ) {
                if(strncasecmp(month_s, mons[i],3) == 0 ) { 
                    mon = i; 
                    break; 
                }
            }

            if( mon >= 0 ) 
            {
                struct tm tm = {
                    .tm_sec = ss,
                    .tm_min = mm,
                    .tm_hour = hh,
                    .tm_mday = day,
                    .tm_mon = mon,
                    .tm_year = year - 1900
                };

                // assume TZ in header will be applied below if numeric
                time_t t = timegm(&tm);

                if( t != (time_t)-1 ) {
                    // handle numeric timezone like +0200
                    int tzsign = 0, tzh=0, tzm=0;

                    if( (tzs[0] == '+' || tzs[0] == '-') && (sscanf(tzs+1, "%2d%2d", &tzh, &tzm) >= 1) ) {
                        if( tzs[0] == '+' ) 
                            t -= (tzh*3600 + tzm*60);
                        else 
                            t += (tzh*3600 + tzm*60);
                    }

                    ts_out.tv_sec = t;
                    ts_out.tv_nsec = 0;

                    return true;
                }
            }
        }
    }

    return false;
}

// time_parse
uint64_t time_parse(string_view str)
{
    timespec ts;

    if( !time_parse(str, ts) )
        return 0;

    return time_int_safe(ts);
}

} // namespace ion
