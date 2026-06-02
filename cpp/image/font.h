/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_FONT_H__
#define __ION_FONT_H__

#include <ion/image.h>
#include <ion/vector.h>

namespace ion::image
{

/**
 * Font loader + text rendering
 */
class Font
{
public:
    // default constructor / destructor
    Font(); 
    ~Font();

    // load from TTF - /usr/share/fonts/truetype
    static Font* Load(string_view path, float size);
    bool load(string_view path, float size);

    // overlay text
    void text(Image* image, int x, int y, uint8_t color, string_view str) const;
    void text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view str) const;

    // glyph offsets
    inline int glyph(char c) const;
    inline int offset(char c) const;

    // text dimensions
    inline int width(string_view str) const;
    inline int height(string_view str) const;

    inline int2 extents(string_view str) const;
    inline int4 extents(string_view str, int x, int y) const;

private:
    static const uint FirstGlyph = 32;
	static const uint LastGlyph = 155;
	static const uint NumGlyphs = LastGlyph - FirstGlyph;

    struct Glyph { 
        int w, h;
        int x, y;
        int ox,oy;
        int space;
    };

    Glyph glyphs[NumGlyphs];
    Image atlas;
};

} // namespace ion

#include <ion/font.hpp>

#endif

