/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/font.h>
#include <ion/logging.h>
#include <ion/filesystem.h>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION

#include "stb_truetype.h"


namespace ion::image
{

// constructor
Font::Font()
{

} 

// destructor
Font::~Font()
{

}

// load
Font* Font::Load(string_view path, float size)
{
    Font* font = new Font();

    if( !font )
        return NULL;

    if( !font->load(path, size) )
    {
        delete font;
        return NULL;
    }

    return font;
}

// load
bool Font::load(string_view path, float font_height)
{
    // verify that the font file exists and get its size
	const size_t ttf_size = file_size(path);

	if( !ttf_size )
	{
		LogError("Font doesn't exist or empty file: %s", path.data());
 		return false;
	}

	// allocate memory to store the font file
	void* ttf_buffer = malloc(ttf_size);

	if( !ttf_buffer )
	{
		LogError("Failed to allocate %zu byte buffer for reading font: %s", ttf_size, path.data());
		return false;
	}

	// open the font file
	FILE* ttf_file = fopen(path.data(), "rb");

	if( !ttf_file )
	{
		LogError("Failed to open file for reading font: %s", path.data());
		free(ttf_buffer);
		return false;
	}

	// read the font file
	const size_t ttf_read = fread(ttf_buffer, 1, ttf_size, ttf_file);

	fclose(ttf_file);

	if( ttf_read != ttf_size )
	{
		LogError("Only read %zu of %zu bytes of font: %s", ttf_read, ttf_size, path.data());
		free(ttf_buffer);
		return false;
	}

    // build glyph map
    stbtt_bakedchar baked[NumGlyphs];
    atlas.width = atlas.height = 512;

    while(true)
    {
        if( !atlas.Alloc(atlas.width, atlas.height, IMAGE_ALPHA | IMAGE_UINT8) )
            return false;

		const int res = stbtt_BakeFontBitmap((uint8_t*)ttf_buffer, 0, font_height, 
										     atlas.data, atlas.width, atlas.height,
									         FirstGlyph, NumGlyphs, baked);

        if( res == 0 ) {
            LogError("Failed to pack font bitmap for %s", path.data());
            free(ttf_buffer);
            return false;
        }
        else if( res > 0 ) {
            break;
        }

        // enlarge to fit
        atlas.width *= 2;
        atlas.height *= 2;
    }

    // store texture coordinates
	for( uint n=0; n < NumGlyphs; n++ )
	{
		glyphs[n].x = baked[n].x0;
		glyphs[n].y = baked[n].y0;
		glyphs[n].w = baked[n].x1 - baked[n].x0;
		glyphs[n].h = baked[n].y1 - baked[n].y0;

		glyphs[n].ox = baked[n].xoff;
		glyphs[n].oy = baked[n].yoff;

        glyphs[n].space = baked[n].xadvance;
	}

	LogVerbose("Loaded %u glyphs for font %s into %ux%u bitmap", NumGlyphs, basename(path).c_str(), atlas.width, atlas.height);
	free(ttf_buffer);
    return true;
}

// map pixel coverage (0..255) to palette index range [base .. base+levels-1].
static inline uint8_t coverage_to_index(uint8_t coverage, int index, int levels)
{
    if( levels <= 1 ) return index;
    const int lev = (coverage * (levels-1) + 127) / 255; // round
    return uint8_t(index + lev);
}

// compost a cropped subset of src image into dst with gradient mapping applied
static inline void blit(const Image* src, int sx, int sy, Image* dst, int dx, int dy, 
				 		uint width, uint height, uint8_t color, uint8_t levels=1)
{
	if( !width || !height )
		return;

	for( uint y=0; y < height; y++ )
	{
		const int src_y = sy + y;
		const int dst_y = dy + y;
		
		if( src_y < 0 || dst_y < 0 || src_y >= src->height || dst_y >= dst->height )
			continue;

        const uint8_t* const src_ptr = src->data + src_y * src->stride;

		for( uint x=0; x < width; x++ )
		{
			const int src_x = sx + x;
			const int dst_x = dx + x;

			if( src_x < 0 || dst_x < 0 || src_x >= src->width || dst_x >= dst->width )
				continue;

			const uint8_t cov = src_ptr[src_x];

			if( !cov )
				continue;

			dst->setPixel(dst_x, dst_y, coverage_to_index(cov, color, levels));
		}
    }
}

// text
void Font::text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view str) const
{
	if( !image || str.empty() )
		return;

	y += height(str); // adjust baseline

	for( int n=0; n < str.size(); n++ )
	{
		const int c = glyph(str[n]);

		blit(&atlas, glyphs[c].x, glyphs[c].y, 
			 image, x + glyphs[c].ox, y + glyphs[c].oy, 
			 glyphs[c].w, glyphs[c].h, color, levels);

		/*LogDebug("'%c' -> font glyph %u  (%i,%i) (%ix%i)  offset=(%i,%i)  kerning=%i", 
				   str[n], c, glyphs[c].x, glyphs[c].y, glyphs[c].w, glyphs[c].h,
				   glyphs[c].ox, glyphs[c].oy, glyphs[c].space);*/

		x += glyphs[c].space;
	}
}

// text
void Font::text(Image* image, int x, int y, uint8_t color, string_view str) const
{
	text(image, x, y, color, 1, str);
}

} // namespace ion


