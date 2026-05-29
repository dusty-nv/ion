/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty_image.h>
#include <ion/logging.h>
#include <ion/base64.h>
#include <ion/image.h>

#include <sys/uio.h>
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
		workspace += zlen + base64_encode_size(zlen) + 1;
		zstream->avail_in = exp_size;
		zstream->avail_out = zlen;
	}
	else {
		workspace += base64_encode_size(exp_size) + 1; // +1 for <ESC><BS>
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
bool KittyImage::Display(int cx, int cy, uint flags)
{
	x = cx; y = cy;

	// upload if needed
	flags |= this->flags;

	if( flags & KITTY_FLUSH )
		return Flush();

	// move coordinates
	char str[48];

	const int len = snprintf(str, sizeof(str), "\x1B[%d;%dH\x1B_Ga=p,q=1,i=%u,p=%u;", y+1, x+1, id, id);
	const ssize_t res = write(STDOUT_FILENO, str, len);

	if( res < 0 ) {
		LogError("KittyImage - failed to send request to move image %i (errno %i - %s)", id, errno, strerror(errno));
		return false;
	}
	else if( res < len ) {
		LogError("KittyImage - only sent %li of %i bytes from request to move image %i", res, len, id);
		return false;
	}

	return true;
}

// Remove
bool KittyImage::Remove()
{
	char str[32];
	
	const int len = snprintf(str, sizeof(str), "\x1B_Ga=d,d=I,i=%i\x1B\\", id);
	const ssize_t res = write(STDOUT_FILENO, str, len);

	if( res < 0 ) {
		LogError("KittyImage - failed to send request to remove image %i (errno %i - %s)", id, errno, strerror(errno));
		return false;
	}
	else if( res < len ) {
		LogError("KittyImage - only sent %li of %i bytes from request to remove image %i", res, len, id);
		return false;
	}

	flags |= KITTY_FLUSH; // re-upload on display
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

	b64_size -= 1; // skip transmission of NULL terminator

	/*const float img_size = kitty_stride(width, flags) * height;
	LogVerbose("KittyImage - %ux%u=%0.0f  z=%u (%g%%)  b64=%u (%g%%)", 
			   width, height, img_size, in_size, float(in_size)/img_size,
			   b64_size, float(b64_size)/img_size);*/

	// write kitty protocol image in chunks
	// 
    //  <ESC>_Gf=32,s=<w>,v=<h>,m=1;<encoded pixel data first chunk><ESC><BS>
    //  <ESC>_Gm=1;<encoded pixel data second chunk><ESC><BS>
    //  <ESC>_Gm=0;<encoded pixel data last chunk><ESC><BS>
	//
	const char* cont = "\x1B\\\x1B_Gm=1;";
	const char* last = "\x1B\\\x1B_Gm=0;";
	const char* term = "\x1B\\";

	char header[64];

	snprintf(header, sizeof(header), "\x1B[%d;%dH\x1B_Ga=T,q=1,f=%u,i=%u,p=%u,s=%d,v=%d,m=%d%s;",
			 y+1, x+1, kitty_channels(flags) * 8, id, id, width, height,
			 b64_size > KITTY_CHUNK_SIZE ? 1 : 0, zstream ? ",o=z" : "");

	iovec iov[IOV_MAX];
	uint iov_count = 0;
	uint iov_bytes = 0;

	while( iov_bytes < b64_size )
	{
		const uint chunk_size = ion::min(b64_size - iov_bytes, KITTY_CHUNK_SIZE);
		const bool chunk_cont = (iov_bytes + chunk_size < b64_size);
		
		if( iov_count + 3 >= IOV_MAX ) {
			LogError("KittyImage - %ux%u image with %u byte encoded buffer exceeded the maximum number of chunks (%u)", width, height, b64_size, IOV_MAX);
			return false;
		}

		if( iov_bytes == 0 ) {
			iov[iov_count].iov_base = header;
			iov[iov_count++].iov_len = strlen(header);
		}
		else if( chunk_cont ) {
			iov[iov_count].iov_base = (void*)cont;
			iov[iov_count++].iov_len = 9;
		}
		else {
			iov[iov_count].iov_base = (void*)last;
			iov[iov_count++].iov_len = 9;
		}

		iov[iov_count].iov_base = b64_data + iov_bytes;
		iov[iov_count++].iov_len = chunk_size;

		if( !chunk_cont ) {
			iov[iov_count].iov_base = (void*)term;
			iov[iov_count++].iov_len = 2;
		}

		iov_bytes += chunk_size;
	}

	const ssize_t iov_sent = writev(STDOUT_FILENO, iov, iov_count);

	if( iov_sent < 0 ) {
		LogError("KittyImage - failed to send %u byte encoding for %ux%u image (errno %i - %s)", b64_size, width, height, errno, strerror(errno));
		return false;
	}
	else if( iov_sent < b64_size ) {
		LogError("KittyImage - sent less bytes than expected for encoded %ux%u image (%li vs %u)", width, height, iov_sent, b64_size);
		return false;
	}

	flags &= ~KITTY_FLUSH;
	return true;
}

} // namespace ion

