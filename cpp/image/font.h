/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_FONT_H__
#define __ION_FONT_H__

#include <ion/image.h>
#include <ion/vector.h>
#include <ion/kwargs.h>


namespace ion::image
{

/**
 * TTF font loader + text rendering
 *
 * Fonts are looked up by typeface name or TTF path under:
 *   /usr/share/fonts/truetype
 *
 * If the static Font::Load() function is used, it will cache references
 * and return previously loaded instances of the same font name and size.
 * In this case, use Release() / SAFE_RELEASE() instead of delete to free.
 */
class Font
{
public:
    // constructor/destructor
    Font(); 
    ~Font();

    // reference caching
    inline void Release();
    inline void AddReference();

    // load from TTF (size is height in pixels)
    static Font* Load(string_view name, float size);
    bool load(string_view name, float size);
    inline bool loaded() const;

    // overlay text
    inline int2 text(Image* image, int x, int y, uint8_t color, string_view str) const;
    inline int2 text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view str) const;
    kwargs int2 text(Image* image, int x, int y, uint8_t color, string_view fmt, Args&&... args) const;
    kwargs int2 text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view fmt, Args&&... args) const;
    
    // glyph offsets
    inline int glyph(char c) const;
    inline int offset(char c) const;

    // text dimensions
    inline int width(string_view str) const;
    inline int height(string_view str) const;

    inline int2 extents(string_view str) const;
    inline int4 extents(string_view str, int x, int y) const;

private:
    static const uint MaxLength = 256;
    static const uint InitGlyph = 32;
	static const uint LastGlyph = 155;
	static const uint NumGlyphs = LastGlyph - InitGlyph;

    struct Glyph { 
        int w, h;
        int x, y;
        int ox,oy;
        int advance;
        //int kerning[NumGlyphs];
    };

    Glyph glyphs[NumGlyphs];
    Image atlas;
    string name;

    int ascent;
    int descent;
    int lineGap;
    int refCount;
    
    float scale;
    float size;
};

} // namespace ion

#include <ion/font.hpp>

#endif

