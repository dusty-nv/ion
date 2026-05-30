/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/logging.h>

#include <png.h>


namespace ion
{

// encoder workspace
struct png_enc
{
    png_structp lib;
    png_infop info;
    uint8_t** rows;
    uint8_t* data;
    size_t size;
    size_t capacity;
};

// I/O callbacks
static void png_write_mem(png_structp png_ptr, png_bytep data, png_size_t length)
{
    png_enc* png = (png_enc*)png_get_io_ptr(png_ptr);

    if( png->size + length > png->capacity )
    {
        png->capacity = png->capacity ? (png->capacity * 2 + length) : (length * 2);
        png->data = (uint8_t*)realloc(png->data, png->capacity); 
    }

    memcpy(png->data + png->size, data, length); 
    png->size += length;
}

static void png_flush_mem(png_structp) {}

// initialize encoder
static png_enc* png_create_encoder()
{
    png_enc* png = (png_enc*)malloc(sizeof(png_enc));

    if( !png ) {
        LogError("Failed to allocate %zu bytes for libpng context", sizeof(png_enc));
        return NULL;
    }

    memset(png, 0, sizeof(png_enc));

    png->lib = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png->info = png_create_info_struct(png->lib);

    if( !png->lib || !png->info ) {
        LogError("Failed to initialize libpng when encoding image");
        SAFE_FREE(png);
        return NULL;
    }

    if( setjmp(png_jmpbuf(png->lib)) ) {
        LogError("Failed to initialize libpng (jmpbuf error)");
        SAFE_FREE(png);
        return NULL;
    }
    
    png_set_write_fn(png->lib, png, png_write_mem, png_flush_mem);
    return png;
}

// free resources
void png_free_encoder(png_enc* png)
{
    if( !png )
        return;

    if( png->info )
        png_destroy_write_struct(&png->lib, &png->info);

    SAFE_FREE(png->rows);
    SAFE_FREE(png);
}

// PNG colorspace conversion
static inline int png_color_type(uint flags)
{
    if( flags & IMAGE_PALETTE )
        return PNG_COLOR_TYPE_PALETTE;
    else if( flags & IMAGE_RGBA )
        return PNG_COLOR_TYPE_RGBA;
    else if( flags & IMAGE_RGB )
        return PNG_COLOR_TYPE_RGB;
    else
        return -1;
}

// encode to PNG
uint Image::Encode(uint8_t** out, uint quality)
{ 
    if( !png ) 
    {
        // create encoder context
        png = png_create_encoder();

        if( !png )
            return 0;
    
        // set metadata
        png_set_IHDR(png->lib, png->info, width, height, image_type_depth(flags), 
                    png_color_type(flags), PNG_INTERLACE_NONE, 
                    PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

        if( flags & IMAGE_PALETTE ) {
            const uint colors = image_palette_colors(flags);
            png_set_PLTE(png->lib, png->info, (png_colorp)palette, colors);

            if( flags & IMAGE_ALPHA )
                png_set_tRNS(png->lib, png->info, palette + colors * 3, colors, NULL);
        }

        // setup row pointers
        png->rows = (uint8_t**)malloc(sizeof(png_bytep) * height);

        for( int y=0; y< height; y++)
            png->rows[y] = data + y * stride;
    }

    png->size = 0; // reset buffer

    // write encoded output
    png_write_info(png->lib, png->info);
    png_write_image(png->lib, png->rows);
    png_write_end(png->lib, png->info);

    if( !png->size ) {
        LogWarning("PNG encoding did not output any bytes for %ux%u %u-bit image", width, height, image_bit_depth(flags));
        return 0;
    }

    if( out != NULL )
        *out = png->data;

    return png->size;
}

} // namespace ion

