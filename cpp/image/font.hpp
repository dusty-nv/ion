/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_FONT_HPP__
#define __ION_FONT_HPP__

#include <ion/font.h>


namespace ion::image
{

// release reference
inline void Font::Release() {
    if( --refCount <= 0 ) 
        delete this;
}

// add reference
inline void Font::AddReference() {
    refCount++;
}

// loaded check
inline bool Font::loaded() const {
    return atlas.width;
}

// char->glyph mapping
inline int Font::glyph(char c) const {
    return ion::max(ion::min(uint8_t(c), LastGlyph), InitGlyph) - InitGlyph;
}

// glyph baseline offset
inline int Font::offset(char c) const {
    return -glyphs[glyph(c)].oy;
}

// text extents width
inline int Font::width(string_view str) const 
{
    int x = 0; const int len = str.size();

    for( int n=0; n < len; n++ ) 
    {
        const int c = glyph(str[n]);
        x += glyphs[c].advance;

        /*if( n < len-1 )
            x += glyphs[c].kerning[glyph(str[n+1])];*/
    }

    return x;
}

// text extents height
inline int Font::height(string_view str) const
{
    int y = 0; const int len = str.size();

    for( int n=0; n < len; n++ )
        y = ion::max(y, offset(str[n]));
    
    return y;
}

// text size extents
inline int2 Font::extents(string_view str) const {
    return int2(width(str), height(str));
}

// text rectangle extents
inline int4 Font::extents(string_view str, int x, int y) const {
    const int w = width(str); const int h = height(str);
    return int4(x, y, x + w, y + h);
}

// text overload
inline int2 Font::text(Image* image, int x, int y, uint8_t color, string_view str) const {
    return text(image, x, y, color, 1, str);
}

// text formatting
kwargs int2 Font::text(Image* image, int x, int y, uint8_t color, string_view fmt, Args&&... args) const {
    return text(image, x, y, color, 1, fmt, std::forward<Args>(args)...);
}

// text formatting
kwargs int2 Font::text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view fmt, Args&&... args) const 
{
    if( std::strchr(fmt.data(), '%') == nullptr )
        return text(image, x, y, color, levels, fmt);

    char str[MaxLength];
    const int n = std::snprintf(str, MaxLength, fmt, std::forward<Args>(args)...);

    if( n < MaxLength )
        return text(image, x, y, color, levels, str);

    char* dyn = new char[n + 1];
    std::snprintf(dyn, n + 1, fmt, std::forward<Args>(args)...);
    const int2 dims = text(image, x, y, color, levels, dyn);
    delete[] dyn;
    return dims;
    #undef kwargs
}

// text overlay
int2 Font::text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view str) const
{
    const int len = str.size();

	if( !image || !len )
		return int2();

    int px = x, xmax = x;
	int py = y + height(str); // adjust baseline
    
	for( int n=0; n < len; n++ )
	{
        if( str[n] == '\n' ) {
            py += ascent - descent + lineGap;
            px = x; continue;
        }

		const int c = glyph(str[n]);

		image_overlay(&atlas, glyphs[c].x, glyphs[c].y, 
			          image, px + glyphs[c].ox, py + glyphs[c].oy, 
			          glyphs[c].w, glyphs[c].h, color, levels);

		px += glyphs[c].advance;
        xmax = ion::max(px, xmax);

        /*if( n < len-1 )
            px += glyphs[c].kerning[glyph(str[n+1])] * scale;*/
	}

    return int2(xmax - x, py - y);
}

} // namespace ion

namespace ion { using namespace ion::image; }

#endif

