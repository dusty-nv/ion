/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IMAGE_HPP__
#define __ION_IMAGE_HPP__

#include <ion/image.h>
#include <cstring>

namespace ion::image
{

//-----------------------------------------------------------------------------
// Image format fields
//-----------------------------------------------------------------------------
inline uint image_channels(uint flags) 
{
    if( (flags & IMAGE_RGBA) == IMAGE_RGBA )
        return 4;
    else if( (flags & IMAGE_RGB) == IMAGE_RGB )
        return 3;
    else if( (flags & IMAGE_ALPHA) == IMAGE_ALPHA )
        return 1;
    else
        return 0;
}

// per-component bit depth
inline uint image_type_depth(uint flags)
{
    if( flags & IMAGE_UINT8 )
        return 8;
    else if( flags & IMAGE_UINT4 )
        return 4;
    else if( flags & IMAGE_FLOAT )
        return 32;
    else
        return 0;
}

// image format strings
inline const char* image_format_str(uint flags)
{
    if( (flags & IMAGE_RGBA) == IMAGE_RGBA )
        return "RGBA";
    else if( (flags & IMAGE_RGB) == IMAGE_RGB )
        return "RGB";
    else if( (flags & IMAGE_ALPHA) == IMAGE_ALPHA )
        return "alpha";
    else
        return "";
}

// per-pixel bit depth
inline uint image_bit_depth(uint flags) {
    return image_type_depth(flags) * ((flags & IMAGE_PALETTE) ? 1 : image_channels(flags));
}

// bytes per line
inline uint image_stride(uint width, uint flags) {
    return width * image_bit_depth(flags) / 8;
}

// total bytes per image
inline uint image_size(uint width, uint height, uint flags) {
    return height * image_stride(width, flags);
}

// palette entries (16 for 4-bit and 256 for 8-bit)
inline uint image_palette_colors(uint flags) {
    return (flags & IMAGE_PALETTE) ? (1 << image_bit_depth(flags)) : 0;
}

// palette table size (16 or 256 RGB/RGBA colors)
inline uint image_palette_size(uint flags) {
    return image_palette_colors(flags) * image_channels(flags);
}

// map pixel coverage (0..255) to palette index range [base .. base+levels-1]
inline uint8 image_palette_coverage(uint8 coverage, int index, int levels)
{
    if( levels <= 1 ) return index;
    const int lev = (coverage * (levels-1) + 127) / 255; // round
    return uint8_t(index + lev);
}

//-----------------------------------------------------------------------------
// Color packing
//-----------------------------------------------------------------------------
inline uint32_t pack_rgb(uint8 r, uint8 g, uint8 b) {
    return ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

inline uint32_t pack_bgr(uint8 r, uint8 g, uint8 b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

inline uint32_t pack_rgba(uint8 r, uint8 g, uint8 b, uint8 a=255) {
    return ((uint32_t)a << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
}

inline uint32_t pack_bgra(uint8 r, uint8 g, uint8 b, uint8 a=255) {
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

//-----------------------------------------------------------------------------
// Pixel accessors
//-----------------------------------------------------------------------------
inline void Image::setPixel(uint x, uint y, uint8 index) 
{
    /*if( x >= width || y >= height ) {
        LogWarning("Image pixel %u %u is out of bounds", x, y);
        return;
    }*/

    if( flags & IMAGE_UINT4 ) 
    {
        uint8_t* row = data + y * stride;
        const int offset = x>>1;

        if( (x & 1) == 0 ) 
            row[offset] = (row[offset] & 0x0F) | (uint8_t)(index<<4);
        else
            row[offset] = (row[offset] & 0xF0) | (uint8_t)(index & 0x0F);
    }
    else {
        data[y*stride+x] = index;
    }
}

inline void Image::setPixel(uint x, uint y, uint8 r, uint8 g, uint8 b) {
    const uint32_t rgb = pack_rgb(r,g,b);
    memcpy(data + y*stride+x, &rgb, 3);
}

inline void Image::setPixel(uint x, uint y, uint8 r, uint8 g, uint8 b, uint8 a) {
    *((uint32_t*)(data + y*stride+x)) = pack_rgba(r,g,b,a);
}

inline void Image::setPalette(uint8 index, uint8 r, uint8 g, uint8 b) {
    uint8_t* ptr = palette + index * 3;
    ptr[0] = r; ptr[1] = g; ptr[2] = b;
}

inline void Image::setPalette(uint8 index, uint8 r, uint8 g, uint8 b, uint8 a) {
    setPalette(index, r, g, b);
    palette[image_palette_colors(flags) * 3 + index] = a;
}

//-----------------------------------------------------------------------------
// Area fill
//-----------------------------------------------------------------------------
inline void Image::fill(uint8 index, uint8 levels) {
    memset(data, index + levels - 1, size);
}

// fill background (RGBA)
inline void Image::fill(uint8 r, uint8 g, uint8 b, uint8 a) {
    std::fill_n((uint*)data, width * height, pack_rgba(r,g,b,a));
}

// fill background (RGB)
inline void Image::fill(uint8 r, uint8 g, uint8 b) 
{
    const uint32_t rgb = pack_rgb(r,g,b);
    const size_t count = width * height;

    for( size_t n=0; n < count; n++ )
        memcpy(data + n*3, &rgb, 3);
}

// fill area (palette)
inline void Image::fill(int x1, int y1, int x2, int y2, uint8 index, uint8 levels) 
{
    x1 = ion::min(ion::max(x1,0), width);
    x2 = ion::min(ion::max(x2,0), width);
    y1 = ion::min(ion::max(y1,0), height);
    y2 = ion::min(ion::max(y2,0), height);

    const int W = x2 - x1;
    const int D = (flags & IMAGE_UINT8) ? 1 : 2;

    if( W <= 0 )
        return;

    index += levels - 1;

    if( flags & IMAGE_UINT4 )
        index |= (uint8_t)(index << 4);

    for( int y=y1; y < y2; y++ )
        memset(data + y * stride + (x1 / D), index, W / D);
}

// fill area (RGB)
inline void Image::fill(int x1, int y1, int x2, int y2, uint8 r, uint8 g, uint8 b) 
{
    x1 = ion::min(ion::max(x1,0), width);
    x2 = ion::min(ion::max(x2,0), width);
    y1 = ion::min(ion::max(y1,0), height);
    y2 = ion::min(ion::max(y2,0), height);

    const uint C = pack_rgb(r,g,b);
    const uint D = image_bit_depth(flags) / 8;
    const  int W = x2 - x1;
    const  int X = x1 * D;
    const  int S = W * D;

    if( W <= 0 )
        return;

    for( int y=y1; y < y2; y++ )
        memcpy(data + y * stride + X, &C, S);
}

// fill area (RGBA)
inline void Image::fill(int x1, int y1, int x2, int y2, uint8 r, uint8 g, uint8 b, uint8 a) 
{
    x1 = ion::min(ion::max(x1,0), width);
    x2 = ion::min(ion::max(x2,0), width);
    y1 = ion::min(ion::max(y1,0), height);
    y2 = ion::min(ion::max(y2,0), height);

    const uint C = pack_rgba(r,g,b,a);
    const uint D = image_bit_depth(flags) / 8;
    const  int W = x2 - x1;
    const  int X = x1 * D;

    if( W <= 0 )
        return;

    for( int y=y1; y < y2; y++ )
        std::fill_n((uint*)(data + y * stride + X), W, C);
}

//-----------------------------------------------------------------------------
// Rect outline + fill
//-----------------------------------------------------------------------------
inline void Image::rect(int x1, int y1, int x2, int y2, uint8 fill_color, uint8 fill_levels,
                        uint8 line_color, uint8 line_levels, float line_thickness ) 
{
    const bool outline = (line_levels > 0 && line_thickness > 0);

    x1 = ion::min(ion::max(x1,0), width);
    x2 = ion::min(ion::max(x2,0), width);
    y1 = ion::min(ion::max(y1,0), height);
    y2 = ion::min(ion::max(y2,0), height);

    if( x2 - x1 <= 0 || y2 - y1 <= 0 )
        return;
    
    if( fill_levels > 0 ) {
        const float ht = outline ? line_thickness * 0.5f : 0;
        fill(x1 + ht, y1 + ht, x2 - ht, y2 - ht, fill_color + fill_levels - 1);
    }

    if( outline ) {
        line(x1, y1, x2, y1, line_thickness, line_color, line_levels);
        line(x2, y1, x2, y2, line_thickness, line_color, line_levels);
        line(x1, y2, x2, y2, line_thickness, line_color, line_levels);
        line(x1, y1, x1, y2, line_thickness, line_color, line_levels);
    }
}

//-----------------------------------------------------------------------------
// Line segments
//-----------------------------------------------------------------------------
inline void Image::line(const int2& p1, const int2& p2, float thickness, uint8 color, uint8 levels) {
    line(p1.x, p1.y, p2.x, p2.y, thickness, color, levels);
}

inline void Image::line(const int2& p1, const int2& p2, float thickness, uint8 r, uint8 g, uint8 b, uint8 a) {
    line(p1.x, p1.y, p2.x, p2.y, thickness, r, g, b, a);
}

inline void Image::lines(const int2* pt, uint n, float thickness, uint8 color, uint8 levels) {
    for( uint i=0; i < n-1; i++ ) line(pt[i], pt[i+1], thickness, color, levels);
}

inline void Image::lines(const int2* pt, uint n, float thickness, uint8 r, uint8 g, uint8 b, uint8 a) {
    for( uint i=0; i < n-1; i++ ) line(pt[i], pt[i+1], thickness, r, g, b, a);
}

//-----------------------------------------------------------------------------
// Composition & overlays
//-----------------------------------------------------------------------------
inline void image_overlay(const Image* src, int sx, int sy, Image* dst, int dx, int dy, 
				 		  uint width, uint height, uint8 color, uint8 levels=1)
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

			const uint8 cov = src_ptr[src_x];

			if( !cov )
				continue;

			dst->setPixel(dst_x, dst_y, image_palette_coverage(cov, color, levels));
		}
    }
}

class Font; // generate palettized test plot
void image_palette_plot(Image* img, Font* font=NULL); 

} // namespace ion

namespace ion { using namespace ion::image; }

#endif
