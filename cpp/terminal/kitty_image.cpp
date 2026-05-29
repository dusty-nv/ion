/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty_image.h>
#include <ion/logging.h>
#include <ion/base64.h>
#include <ion/image.h>

#include <zlib.h>


namespace ion::kitty
{
	
static uint32_t KITTY_IMAGE_ID_COUNT = 0;  // incremental ID assignment
constexpr size_t KITTY_CHUNK_SIZE = 4096;  // transmission chunk size limit


// color channels per format
static inline uint32_t kitty_channels(uint32_t flags)
{
	if( flags & KITTY_RGB || flags & KITTY_BGR )
		return 3;
	else if( flags & KITTY_RGBA || flags & KITTY_BGRA )
		return 4;
	else
		return 0;
} 

// default stride (no padding)
static inline uint32_t kitty_stride(uint32_t width, uint32_t flags) {
	return kitty_channels(flags) * width;
} 

// unpack ARGB->RGB24
static void kitty_unpack_rgb(uint32_t* src, uint8_t* dst, int width, int height)
{
    for( int y=0; y < height; y++) 
	{    
        int x = width;
        while (x >= 4) {
            uint32_t p0 = src[0], p1 = src[1], p2 = src[2], p3 = src[3];
            // extract and store 12 bytes (r,g,b) for each pixel; order depends on endianness/layout
            dst[0]= (p0>>16)&0xFF; dst[1]= (p0>>8)&0xFF; dst[2]= p0&0xFF;
            dst[3]= (p1>>16)&0xFF; dst[4]= (p1>>8)&0xFF; dst[5]= p1&0xFF;
            dst[6]= (p2>>16)&0xFF; dst[7]= (p2>>8)&0xFF; dst[8]= p2&0xFF;
            dst[9]= (p3>>16)&0xFF; dst[10]= (p3>>8)&0xFF; dst[11]= p3&0xFF;
            src += 4; dst += 12; x -= 4;
        }
        while (x--) { uint32_t p = *src++; *dst++ = (p>>16)&0xFF; *dst++ = (p>>8)&0xFF; *dst++ = p&0xFF; }
    }
}


//-----------------------------------------------------------------------------
// KittyImage
//-----------------------------------------------------------------------------
KittyImage::KittyImage() : data(NULL), work(NULL), id(0), size(0),
						   width(0), height(0), stride(0), padding(0),
						   flags(0), x(-1), y(-1), zstream(NULL)
{
	
}

// destructor
KittyImage::~KittyImage()
{
	if( zstream != NULL ) 
	{
		deflateEnd(zstream);
		zstream = NULL;
	}

	SAFE_FREE(data);
	work = NULL; // came out of same allocation as data
}

// Alloc
bool KittyImage::Alloc(uint width, uint height)
{
	return Alloc(width, height, 0, KITTY_RGB | KITTY_COMPRESSION_FAST);
}

// Alloc
bool KittyImage::Alloc(uint width, uint height, uint flags)
{
	return Alloc(width, height, stride, flags);
}

// Alloc
bool KittyImage::Alloc(uint width, uint height, uint stride, uint flags)
{
	if( !(flags & KITTY_RGB || flags & KITTY_BGR || flags & KITTY_RGBA || flags & KITTY_BGRA) ) 
	{
		LogError("KittyImage - must specify one of the image format flags (ex. KITTY_RGB)");
		return false;
	}

	if( width == 0 || height == 0 ) 
	{
		LogError("KittyImage - invalid width/height dimensions (%u x %u)", width, height);
		return false;
	}

	// calculate stride + padding
	const uint exp_stride = kitty_stride(width, flags);
	const uint exp_size = exp_stride * height;

	if( stride == 0 ) {
		stride = exp_stride;
	}
	else if( stride > exp_stride ) {
		padding = (stride - exp_stride) / width;
	}
	else if( stride < exp_stride ) 
	{
		LogError("KittyImage - unexpected stride of %u bytes for %u x %u image (less than expected %u bytes)", stride, width, height, exp_stride);
		return false;
	}
	
	// allocate buffers
	uint workspace = size = stride * height;
	
	if( padding > 0 ) // pixel unpacking
		workspace += exp_size; 

	if( flags & KITTY_COMPRESSION_FAST || flags & KITTY_COMPRESSION_BEST ) 
	{
		zstream = new z_stream_s();
		deflateInit(zstream, (flags & KITTY_COMPRESSION_FAST) ? Z_BEST_SPEED : Z_BEST_COMPRESSION);
		const uint zlen = deflateBound(zstream, exp_size);
		workspace += zlen + base64_encode_size(zlen);
		zstream->avail_in = exp_size;
		zstream->avail_out = zlen;
	}
	else {
		workspace += base64_encode_size(exp_size);
	}

	data = (uint8_t*)malloc(workspace);
	work = data + size;

	if( !data ) 
	{
		LogError("KittyImage - failed to allocate %u bytes for %u x %u image", workspace, width, height);
		return false;
	}

	if( zstream != NULL ) 
	{	
		if( padding > 0 ) {
			zstream->next_in = work;
			zstream->next_out = work + exp_size;
		}
		else {
			zstream->next_in = data;
			zstream->next_out = work;
		}
	}

	this->id = ++KITTY_IMAGE_ID_COUNT;
	
	this->flags = flags;
	this->width = width;
	this->height = height;
	this->stride = stride;

	return true;
}

// Load
bool KittyImage::Load(string_view path, uint flags)
{
	return Load(path, 0, 0, flags);
}

// Load
bool KittyImage::Load(string_view path, uint width, uint height, uint flags)
{
	uint32_t channels = kitty_channels(flags);

	if( !channels ) {
		flags |= KITTY_RGB;
		channels = 3;
	}

	if( !(flags & KITTY_COMPRESSION_FAST || flags & KITTY_COMPRESSION_BEST) )
		flags |= KITTY_COMPRESSION_FAST;

	uint8_t* img = loadImage(path, width, height, channels);

	if( !img )
		return false;

	if( !Alloc(width, height, width * channels, flags) ) {
		free(img);
		return false;
	}

	memcpy(data, img, size); // TODO use existing buffer
	free(img);

	this->flags |= KITTY_FLUSH;
	return true;
}

// Display
bool KittyImage::Display(int x, int y, uint flags)
{
	flags |= this->flags;

	if( flags & KITTY_FLUSH ) {
		printf("\x1B[%d;%dH", y+1, x+1);

		if( !Flush() )
			return false;
	}
	else {
		printf("\x1B[%d;%dH\x1B_Ga=p,q=1,i=%u,p=%u;", y+1, x+1, id, id);
    	fflush(stdout);
	}

	this->x = x;
	this->y = y;
	
	return true;
}

// Flush
bool KittyImage::Flush()
{
	uint8_t* in_data = data;
	uint32_t in_size = size;
	
	// unpacking
	if( padding > 0 ) {
		kitty_unpack_rgb((uint32_t*)data, work, width, height);
		in_size = kitty_stride(width, flags) * height;
		in_data = work;
	}

	// compression
	if( zstream != NULL )
	{
		const uint avail_in = zstream->avail_in;
		const uint avail_out = zstream->avail_out;
		uint8_t* const next_in = zstream->next_in;
		uint8_t* const next_out = zstream->next_out;

		do {
			const int res = deflate(zstream, Z_FINISH);

			if( res == Z_STREAM_ERROR ) {
				LogError("KittyImage - zlib error compressing %ux%u image (ID=%u)", width, height, id);
				return false;
			}
		} while( zstream->avail_out == 0 );

		if( zstream->avail_in != 0 ) {
			LogError("KittyImage - %u bytes remaining (%zu out) from zlib partial compression of %ux%u image (ID=%u)", zstream->avail_in, zstream->total_out, width, height, id);
			return false;
		}

		in_data = work + (padding > 0 ? in_size : 0);
		in_size = zstream->total_out;

		deflateReset(zstream); //deflateResetKeep(zstream);

		zstream->next_in = next_in;
		zstream->next_out = next_out;
		zstream->avail_in = avail_in;
		zstream->avail_out = avail_out;
		zstream->total_out = 0;
	}

	// base64 encoding
	uint8_t* b64_data = in_data + in_size;
	uint32_t b64_size = base64_encode_size(in_size);
	const ssize_t res = base64_encode(in_data, in_size, b64_data, b64_size);

	if( res < 0 ) {
		LogError("KittyImage - failed to base64 encode %u bytes (%li)", in_size, res);
		return false;
	}

	// write kitty protocol image in chunks
	// 
    //  <ESC>_Gf=32,s=<w>,v=<h>,m=1;<encoded pixel data first chunk><ESC>
    //  <ESC>_Gm=1;<encoded pixel data second chunk><ESC>
    //  <ESC>_Gm=0;<encoded pixel data last chunk><ESC>
	//
	uint32_t sent_bytes = 0;

    while( sent_bytes < b64_size ) {
        const size_t chunk_size = ion::min(b64_size - sent_bytes, KITTY_CHUNK_SIZE);
        const int continue_next = !!(sent_bytes + chunk_size < b64_size);

        if (sent_bytes == 0) {
            fprintf(stdout, "\x1B_Ga=T,q=1,f=%u,i=%u,p=%u,s=%d,v=%d,m=%d%s;", 
				kitty_channels(flags) * 8, id, id, width, height, 
                continue_next, zstream ? ",o=z" : "");
        } else {
            fprintf(stdout,"\x1B_Gm=%d;", continue_next);
        }
        
		fwrite(b64_data + sent_bytes, chunk_size, 1, stdout);
        fprintf(stdout, "\x1B\\");

        sent_bytes += chunk_size;
    }

    fflush(stdout);
	flags &= ~KITTY_FLUSH;
	return true;
}

} // namespace ion

