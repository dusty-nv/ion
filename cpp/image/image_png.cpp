/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/logging.h>

#include <png.h>
#include <zlib.h>
#include <unistd.h>


namespace ion::image
{

// encoder workspace
struct png_enc
{
    png_structp lib;
    png_infop info;
    jmp_buf jmpbuf;
    uint8_t** rows;
    uint8_t* data;
    size_t size;
    size_t capacity;
    size_t allocated;
};

static bool png_global_init = false;

// I/O callbacks
static void png_write_mem(png_structp png_ptr, png_bytep data, png_size_t length)
{
    png_enc* png = (png_enc*)png_get_io_ptr(png_ptr);

    if( png->size + length > png->capacity )
    {
        const size_t cap = png->capacity ? png->capacity * 2 + length : length * 2;
        LogDebug("Reallocating PNG encoder memory (%zu->%zu bytes) at %p", png->capacity, cap, png->data);
        png->data = (uint8_t*)realloc(png->data, cap); 
        if( !png->data ) {
            LogError("Failed to reallocate PNG encoder memory (%zu->%zu bytes)", png->capacity, cap);
            return;
        }
        png->capacity = cap;
    }

    memcpy(png->data + png->size, data, length); 
    png->size += length;
}

static void png_flush_mem(png_structp) {}

static void png_log_error(png_structp png_ptr, png_const_charp msg)
{
    png_enc* png = (png_enc*)png_get_error_ptr(png_ptr);
    LogError("PNG error: %s", msg);
    longjmp(png->jmpbuf, 1);
    LogError("PNG error jump failed - terminating process");
    _exit(1); // fallback: unreachable
}

static void png_log_warning(png_structp png_ptr, png_const_charp msg) {
    LogWarning("PNG warning: %s", msg);
}

voidpf png_alloc(png_structp png_ptr, png_alloc_size_t size)
{
    png_enc* png = (png_enc*)png_get_mem_ptr(png_ptr);
    void* ptr = malloc(size);
    png->allocated += ptr ? size : 0;
    LogDebug("libpng malloc(%zu) -> %p  (total: %zu)", size, ptr, png->allocated);
    return ptr;
}

void png_free(png_structp png_ptr, voidpf ptr)
{
    png_enc* png = (png_enc*)png_get_mem_ptr(png_ptr);
    LogDebug("libpng free(%p)", ptr);
    free(ptr);
}

// initialize encoder
static png_enc* png_create_encoder()
{
    png_enc* png = (png_enc*)malloc(sizeof(png_enc));

    if( !png ) {
        LogError("Failed to allocate %zu bytes for libpng context", sizeof(png_enc));
        return NULL;
    }

    memset(png, 0, sizeof(png_enc));

    if( !png_global_init ) {
        png_global_init = true;

    #ifdef PNG_WRITE_DEFLATE_RESET
        LogVerbose("libpng version:  %s (with PNG_WRITE_DEFLATE_RESET)", PNG_LIBPNG_VER_STRING);
    #else
        LogWarning("libpng version:  %s (without PNG_WRITE_DEFLATE_RESET)", PNG_LIBPNG_VER_STRING);
        #warning("Using libpng without extension PNG_WRITE_DEFLATE_RESET")
    #endif
    }

    return png;
}

// free resources
void png_free_encoder(void* ctx)
{
    if( !ctx )
        return;

    png_enc* png = (png_enc*)ctx;
    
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
    const uint64_t time_begin = ion::timestamp();
    png_enc* png = (png_enc*)this->png;
    
    if( !png ) 
    {
        png = png_create_encoder();
        
        if( !png )
            return 0;
    
        this->png = (uint8_t*)png;
        png->rows = (uint8_t**)malloc(sizeof(png_bytep) * height);
        
        for( int y=0; y< height; y++)
            png->rows[y] = data + y * stride;   
    }

    if( !png->lib )
    {
        png->lib = png_create_write_struct_2(PNG_LIBPNG_VER_STRING, png, png_log_error, png_log_warning, png, png_alloc, png_free);
        png->info = png_create_info_struct(png->lib);

        if( !png->lib || !png->info ) {
            LogError("Failed to initialize libpng when encoding image");
            return false;
        }

        // callback handlers
        png_set_write_fn(png->lib, png, png_write_mem, png_flush_mem);
        
        if( setjmp(png->jmpbuf) ) {
            LogError("Failed to encode PNG of %ux%u %u-bit %s image", width, height, image_bit_depth(flags), image_format_str(flags));
            return 0;
        }

        // set metadata
        png_set_IHDR(png->lib, png->info, width, height, image_type_depth(flags), 
                    png_color_type(flags), PNG_INTERLACE_NONE, 
                    PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);

        if( flags & IMAGE_PALETTE ) {
            const uint colors = image_palette_colors(flags);
            png_set_PLTE(png->lib, png->info, (png_colorp)palette, colors);

            if( flags & IMAGE_ALPHA )
                png_set_tRNS(png->lib, png->info, palette + colors * 3, colors, NULL);

            // fastest / lowest-latency for indexed images with RLE runs
            png_set_filter(png->lib, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
            png_set_compression_strategy(png->lib, Z_RLE);
            png_set_compression_level(png->lib, 1);
            png_set_check_for_invalid_index(png->lib, 0);
            
            // pngcrush method 7 (best compression for <= 256-color images)
            /*png_set_compression_level(png->lib, 9);
            png_set_compression_strategy(png->lib, 0);   // Z_DEFAULT_STRATEGY
            png_set_filter(png->lib, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);*/
        }
        else {
            // pngcrush method 12 (middle ground for photo-like content)
            png_set_filter(png->lib, PNG_FILTER_TYPE_BASE, PNG_FILTER_SUB);
            png_set_compression_strategy(png->lib, Z_HUFFMAN_ONLY);
            png_set_compression_level(png->lib, 2);
        }
    }

    png->size = 0; // reset output

    // write encoded output
    png_write_info(png->lib, png->info);
    png_write_image(png->lib, png->rows);
    png_write_end(png->lib, png->info);

#ifdef PNG_WRITE_DEFLATE_RESET
    png_write_deflate_reset(png->lib);
#else
    png_destroy_write_struct(&png->lib, &png->info);
#endif

    if( !png->size ) {
        LogWarning("PNG encoding did not output any bytes for %ux%u %u-bit %s image", width, height, image_bit_depth(flags), image_format_str(flags));
        return 0;
    }

    if( out != NULL )
        *out = png->data;

    /*LogDebug("Encoded %ux%u %u-bit %s image to PNG in %0.3lf ms (%zu bytes)", 
              width, height, image_bit_depth(flags), image_format_str(flags), 
              (ion::timestamp() - time_begin) * ion::NS_TO_MS, png->size);*/
    
    return png->size;
}

} // namespace ion

