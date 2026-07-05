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
Font::Font() : size(0), scale(0)
{
	ascent = 0;
	descent = 0;
	lineGap = 0;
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

#define return_error  free(ttf_buffer); return false

// load
bool Font::load(string_view path, float font_height)
{
	if( loaded() )
		return true;
	
    // verify that the font file exists and get its size
	const size_t ttf_size = file_size(path);

	if( !ttf_size ) {
		LogError("Font doesn't exist or empty file: %s", path.data());
 		return false;
	}

	// allocate memory to store the font file
	uint8_t* ttf_buffer = (uint8_t*)malloc(ttf_size);

	if( !ttf_buffer ) {
		LogError("Failed to allocate %zu byte buffer for reading font: %s", ttf_size, path.data());
		return false;
	}

	// open the font file
	FILE* ttf_file = fopen(path.data(), "rb");

	if( !ttf_file ) {
		LogError("Failed to open file for reading font: %s", path.data());
		return_error;
	}

	// read the font file
	const size_t ttf_read = fread(ttf_buffer, 1, ttf_size, ttf_file);

	fclose(ttf_file);

	if( ttf_read != ttf_size ) {
		LogError("Only read %zu of %zu bytes of font: %s", ttf_read, ttf_size, path.data());
		return_error;
	}

	// get font metrics
	stbtt_fontinfo info; 
	
	if( !stbtt_InitFont(&info, ttf_buffer, 0) ) {
		LogError("Failed to parse TTF font: %s", path.data());
		return_error;
	}

	stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
	scale = stbtt_ScaleForPixelHeight(&info, font_height);
	size = font_height;

    // build glyph map
    stbtt_bakedchar baked[NumGlyphs];
    atlas.width = atlas.height = 512;

    while(true)
    {
        if( !atlas.Alloc(atlas.width, atlas.height, IMAGE_ALPHA | IMAGE_UINT8) )
            return false;

		const int res = stbtt_BakeFontBitmap(ttf_buffer, 0, font_height, 
										     atlas.data, atlas.width, atlas.height,
									         InitGlyph, NumGlyphs, baked);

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

        glyphs[n].advance = baked[n].xadvance;

		/*for( uint m=0; m < NumGlyphs; m++ )
			glyphs[n].kerning[m] = stbtt_GetCodepointKernAdvance(&info, n + InitGlyph, m + InitGlyph);*/
	}

	/*LogDebug("'%c' -> font glyph %u  (%i,%i) (%ix%i)  offset=(%i,%i)  kerning=%i", 
				str[n], c, glyphs[c].x, glyphs[c].y, glyphs[c].w, glyphs[c].h,
				glyphs[c].ox, glyphs[c].oy, glyphs[c].space);*/

	LogVerbose("Loaded %u glyphs for font %s into %ux%u bitmap", NumGlyphs, basename(path).c_str(), atlas.width, atlas.height);

	free(ttf_buffer);
    return true;
}

} // namespace ion


