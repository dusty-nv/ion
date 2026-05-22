/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_STRING_HPP_
#define __ION_STRING_HPP_

#include <ion/string.h>
#include <algorithm>


namespace ion
{

// split
inline vector<string> split( string_view str, char delim, bool keep_empty ) 
{
    vector<string> parts;
    string cur;
    cur.reserve(str.size() / 4);

    for( char ch : str ) 
    {
        if( ch == delim ) 
        {
            if( keep_empty || !cur.empty() ) {
                parts.emplace_back(std::move(cur));
            }
            cur.clear();
        } 
        else {
            cur.push_back(ch);
        }
    }

    if( keep_empty || !cur.empty() ) 
        parts.emplace_back(std::move(cur));

    return parts;
}

// ltrim
inline string& ltrim( string& str ) 
{
    str.erase(
        str.begin(), std::find_if(str.begin(), str.end(),
        [](unsigned char ch){ return !std::isspace(ch); })
    );

    return str;
}

// rtrim
inline string& rtrim( string& str ) 
{
    str.erase(
        std::find_if(str.rbegin(), str.rend(),
        [](unsigned char ch){ return !std::isspace(ch); }).base(), 
        str.end()
    );

    return str;
}

// trim
inline string& trim( string& str ) 
{
    ltrim(str);
    rtrim(str);
    return str;
}

} // namespace ion

#endif