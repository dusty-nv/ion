/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_FONT_HPP__
#define __ION_FONT_HPP__

#include <ion/font.h>


namespace ion::image
{

inline int Font::glyph(char c) const {
    return ion::max(ion::min(c, LastGlyph), FirstGlyph) - FirstGlyph;
}

inline int Font::offset(char c) const {
    return -glyphs[glyph(c)].oy;
}

inline int Font::width(string_view str) const 
{
    int x = 0; const int len = str.size();

    for( int n=0; n < len; n++ )
        x += glyphs[glyph(str[n])].space;

    return x;
}

inline int Font::height(string_view str) const
{
    int y = 0; const int len = str.size();

    for( int n=0; n < len; n++ )
        y = ion::max(y, offset(str[n]));
    
    return y;
}

inline int2 Font::extents(string_view str) const {
    return int2(width(str), height(str));
}

inline int4 Font::extents(string_view str, int x, int y) const {
    const int w = width(str); const int h = height(str);
    return int4(x, y, x + w, y + h);
}

} // namespace ion

namespace ion { using namespace ion::image; }

#endif

