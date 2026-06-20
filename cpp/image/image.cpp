/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/logging.h>
#include <ion/filesystem.h>


namespace ion::image
{

// constructor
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
    void png_free_encoder(void*);
    png_free_encoder(png);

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
    // check for size change
    if( width == width_ && height == height_ && flags == flags_ && data != NULL )
        return true;

    width = width_;
    height = height_;
    flags = flags_;

    SAFE_FREE(data);

    // calculate image size
    stride = image_stride(width, flags);
    size = image_size(width, height, flags);

    if( !size ) {
        LogError("Invalid dimensions or format requested for %ux%u %u-bit %s image (0x%02X)", width, height, image_bit_depth(flags), image_format_str(flags), flags);
        return false;
    }

    // allocate pixel data
    data = (uint8_t*)malloc(size);

    if( !data ) {
        LogError("Failed to allocate %u bytes for %ux%u %u-bit %s image", size, width, height, image_bit_depth(flags), image_format_str(flags));
        return false;
    }

    memset(data, 0, size);

    // allocate color palette (if needed)
    const uint palette_size = image_palette_size(flags);

    if( palette_size > 0 && !palette )
    {
        palette = (uint8_t*)malloc(palette_size);

        if( !palette_size ) {
            LogError("Failed to allocate %u byte palette for %ux%u %u-bit %s image", palette_size, width, height, image_bit_depth(flags), image_format_str(flags));
            return false;
        }

        memset(palette, 255, palette_size);
    }

    LogDebug("Allocated %u bytes for %ux%u %u-bit %s image (%u colors)", 
             size, width, height, image_bit_depth(flags), image_format_str(flags),
             (palette_size > 0) ? image_palette_colors(flags) : 
             (image_channels(flags) == 1) ? 256 : 16777216);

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

// Save
bool Image::Save(string_view path, uint quality)
{
    if( flags & IMAGE_PALETTE ) 
    {
        if( file_extension(path) != "png" ) {
            LogError("Can only save palettized images to PNG format: %s", path.data());
            return false;
        }

        uint8_t* png_data = NULL;
        const uint png_size = Encode(&png_data, quality);

        if( !png_size )
            return false;

        FILE* out = fopen(path.data(), "wb");

        if( !out ) {
            LogError("Failed to open file for writing: %s", path.data());
            return false;
        }

        fwrite(png_data, 1, png_size, out);
        fclose(out);

        LogVerbose("Saved %ux%u %u-bit %s image to %s (%u bytes)",  
                   width, height, image_bit_depth(flags), 
                   image_format_str(flags), path.data(), png_size);

        return true;
    }

    return saveImage(path, data, width, height, image_channels(flags), quality);
}

} // namespace ion



