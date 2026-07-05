/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IMAGE_H__
#define __ION_IMAGE_H__

#include <ion/image_io.h>
#include <ion/vector.h>


namespace ion::image
{

/**
 * Image flags
 */
enum ImageFlags
{
    // Alt modes
    IMAGE_EXTERNAL = (1<<1), // memory is not released
    IMAGE_PALETTE = (1<<2),  // use pixel colormap
    IMAGE_PNG = (1<<3),      // use png encoding
    
    // Data types
    IMAGE_UINT8 = (1<<4),
    IMAGE_UINT4 = (1<<5),
    IMAGE_FLOAT = (1<<6),
    
    // Channels
    IMAGE_ALPHA = (1<<7),
    IMAGE_RGB = (1<<8),
    IMAGE_RGBA = IMAGE_RGB | IMAGE_ALPHA,

    // RGB/RGBA with 8-bit channels
    IMAGE_RGB24 = IMAGE_RGB | IMAGE_UINT8,
    IMAGE_RGBA32 = IMAGE_RGBA | IMAGE_UINT8,

    // Palettized RGB/RGBA with 256 colors
    IMAGE_RGB8 = IMAGE_RGB | IMAGE_PALETTE | IMAGE_UINT8,
    IMAGE_RGBA8 = IMAGE_RGBA | IMAGE_PALETTE | IMAGE_UINT8,

    // Palettized RGB/RGBA with 16 colors
    IMAGE_RGB4 = IMAGE_RGB | IMAGE_PALETTE | IMAGE_UINT4,
    IMAGE_RGBA4 = IMAGE_RGBA | IMAGE_PALETTE | IMAGE_UINT4,    
};

/**
 * Image class
 */
class Image
{
public:
    uint8_t* data;    // pixels or colormap indices
    uint8_t* palette; // if used with IMAGE_PALETTE
    uint8_t* png;     // if encoding with IMAGE_PNG
    
    // dimensions
    uint width;
    uint height;
    uint stride;
    uint size;
    uint flags;

    // default constructor / destructor
    Image(); 
    ~Image();
    
    // construct from existing pointer - specify the format and
    // IMAGE_EXTERNAL if provided memory should not be released
    Image(uint8_t* data, uint width, uint height, uint flags);
    
    // return allocated or loaded image
    static Image* Create(uint width, uint height, uint flags);
    static Image* Load(string_view path, uint width, uint height, uint flags);
    static Image* Load(string_view path, uint flags);  

    // allocate, save, or encode with PNG
    bool Alloc(uint width, uint height, uint flags);
    bool Save(string_view path, uint quality=95);
    uint Encode(uint8_t** png, uint quality=95);
    
    // set pixel data or palette index
    inline void setPixel(uint x, uint y, uint8 color_index);
    inline void setPixel(uint x, uint y, uint8 r, uint8 g, uint8 b);
    inline void setPixel(uint x, uint y, uint8 r, uint8 g, uint8 b, uint8 a);
    
    // set palette colormap entry
    inline void setPalette(uint8 index, uint8 r, uint8 g, uint8 b);
    inline void setPalette(uint8 index, uint8 r, uint8 g, uint8 b, uint8 a);

    // fill background color
    inline void fill(uint8 r, uint8 g, uint8 b);
    inline void fill(uint8 r, uint8 g, uint8 b, uint8 a);
    inline void fill(uint8 color_index, uint8 levels=1);

    // fill area with color
    inline void fill(int x1, int y1, int x2, int y2, uint8 r, uint8 g, uint8 b);
    inline void fill(int x1, int y1, int x2, int y2, uint8 r, uint8 g, uint8 b, uint8 a);
    inline void fill(int x1, int y1, int x2, int y2, uint8 color_index, uint8 levels=1);

    // rect outline + fill
    inline void rect(int x1, int y1, int x2, int y2, 
                     uint8 fill_color, uint8 fill_levels,
                     uint8 line_color, uint8 line_levels, 
                     float line_thickness=1 );

    // line drawing
    void line(int x1, int y1, int x2, int y2, float thickness,
              uint8 color_index, uint8 color_levels=1);

    void line(int x1, int y1, int x2, int y2, float thickness,
              uint8 r, uint8 g, uint8 b, uint8 a=255);

    inline void line(const int2& p1, const int2& p2, float thickness,
                     uint8 color_index, uint8 color_levels=1);

    inline void line(const int2& p1, const int2& p2, float thickness,
                     uint8 r, uint8 g, uint8 b, uint8 a=255);

    inline void lines(const int2* pt, uint n, float thickness,
                      uint8 color_index, uint8 color_levels=1);

    inline void lines(const int2* pt, uint n, float thickness,
                      uint8 r, uint8 g, uint8 b, uint8 a=255);
              
};

} // namespace ion

#include <ion/image.hpp>

#endif

