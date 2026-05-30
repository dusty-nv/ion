/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/logging.h>


namespace ion
{

//-----------------------------------------------------------------------------
// Image format fields
//-----------------------------------------------------------------------------
static inline uint image_channels(uint flags) 
{
    if( flags & IMAGE_RGBA )
        return 4;
    else if( flags & IMAGE_RGB )
        return 3;
    else if( flags & IMAGE_ALPHA )
        return 1;
    else
        return 0;
}

// per-component bit depth
static inline uint image_type_depth(uint flags)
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

// per-pixel bit depth
static inline uint image_bit_depth(uint flags) {
    return image_type_depth(flags) * (flags & IMAGE_PALETTE) ? 1 : image_channels(flags);
}

// bytes per line
static inline uint image_stride(uint width, uint flags) {
    return width * image_bit_depth(flags) / 8;
}

// total bytes per image
static inline uint image_size(uint width, uint height, uint flags) {
    return height * image_stride(width, flags);
}

// palette entries (16 for 4-bit and 256 for 8-bit)
static inline uint image_palette_colors(uint flags) {
    return (flags & IMAGE_PALETTE) ? (1 << image_bit_depth(flags)) : 0;
}

// palette table size (16 or 256 RGB/RGBA colors)
static inline uint image_palette_size(uint flags) {
    return image_palette_colors(flags) * image_channels(flags);
}


//-----------------------------------------------------------------------------
// Image constructor
//-----------------------------------------------------------------------------
Image::Image() : data(NULL), palette(NULL), png(NULL), flags(0),  
                 width(0), height(0), stride(0), size(0)
{

}

// constructor
Image::Image(uint8_t* data, uint width, uint height, uint flags) 
           : data(data), width(width), height(height), 
             flags(flags), palette(NULL), png(NULL)
{
    stride = image_stride(width, flags);
    size = image_size(width, height, flags);
}

// destructor
Image::~Image()
{
    if( !(flags & IMAGE_EXTERNAL) ) 
    {
        SAFE_FREE(data);
        SAFE_FREE(palette);
    }
    else {
        data = NULL;
        palette = NULL;
    }
}

// Alloc
bool Image::Alloc(uint width_, uint height_, uint flags_)
{
    width = width_;
    height = height_;
    flags = flags_;

    // calculate image size
    stride = image_stride(width, flags);
    size = image_size(width, height, flags);

    // allocate pixel data
    data = (uint8_t*)malloc(size);

    if( !data ) {
        LogError("Failed to allocate %u bytes for %ux%u %u-bit image", size, width, height, image_bit_depth(flags));
        return false;
    }

    memset(data, 0, size);

    // allocate color palette (if needed)
    const uint palette_size = image_palette_size(flags);

    if( palette_size > 0 )
    {
        palette = (uint8_t*)malloc(palette_size);

        if( !palette_size ) {
            LogError("Failed to allocate %u byte palette for %ux%u %u-bit image", palette_size, width, height, image_bit_depth(flags));
            return false;
        }

        memset(palette, 255, size);
    }

    return true;
}

// Create
Image* Image::Create(uint width, uint height, uint flags)
{
    Image* img = new Image();

    if( !img->Alloc(width, height, flags) ) {
        delete img;
        return NULL;
    }

    return img;
}

// Load
Image* Image::Load(string_view path, uint width, uint height, uint flags)
{
    uint channels = image_channels(flags);
    uint8_t* data = loadImage(path, width, height, channels);

    if( !data )
        return NULL;

    if( channels == 3 )
        flags |= IMAGE_RGB24;
    else if( channels = 4 )
        flags |= IMAGE_RGBA32;

    return new Image(data, width, height, flags);
}  

// Load
Image* Image::Load(string_view path, uint flags)
{
    return Load(path, 0, 0, flags);
}

// Save (TODO - palette formats)
bool Image::Save(string_view path, uint quality)
{
    return saveImage(path, data, width, height, image_channels(flags), quality);
}

} // namespace ion



