/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty_image.h>
#include <ion/logging.h>
#include <ion/base64.h>
#include <ion/image.h>

#include <sys/uio.h>
#include <limits.h>
#include <zlib.h>


namespace ion::kitty
{
	
static uint32_t KITTY_IMAGE_ID_COUNT = 0;  // incremental ID assignment
constexpr size_t KITTY_CHUNK_SIZE = 4096;  // transmission chunk size limit


// color channels per format
static inline uint kitty_channels(uint flags)
{
	if( flags & KITTY_RGB )
		return 3;
	else if( flags & KITTY_RGBA )
		return 4;
	else
		return 0;
} 

// z-index depth ordering
static inline const char* kitty_z_index(uint flags) {
	if( flags & KITTY_Z_ABOVE ) return ",z=1";
	else if( flags & KITTY_Z_BELOW ) return ",z=-1";
	else if( flags & KITTY_Z_BOTTOM ) return ",z=0";
	else return "";
}

// default stride (no padding)
static inline uint kitty_stride(uint width, uint flags) {
	return kitty_channels(flags) * width;
} 

// default size (no padding)
static inline uint kitty_size(uint width, uint height, uint flags) {
	return kitty_stride(width, flags) * height;
} 

// unpack ARGB->RGB24
static inline void kitty_unpack_rgb(uint32_t* src, uint8_t* dst, int width, int height)
{
    for( int y=0; y < height; y++) 
	{    
        int x = width;
        while (x >= 4) {
            uint p0 = src[0], p1 = src[1], p2 = src[2], p3 = src[3];
            // extract and store 12 bytes (r,g,b) for each pixel; order depends on endianness/layout
            dst[0]= (p0>>16)&0xFF; dst[1]= (p0>>8)&0xFF; dst[2]= p0&0xFF;
            dst[3]= (p1>>16)&0xFF; dst[4]= (p1>>8)&0xFF; dst[5]= p1&0xFF;
            dst[6]= (p2>>16)&0xFF; dst[7]= (p2>>8)&0xFF; dst[8]= p2&0xFF;
            dst[9]= (p3>>16)&0xFF; dst[10]= (p3>>8)&0xFF; dst[11]= p3&0xFF;
            src += 4; dst += 12; x -= 4;
        }
        while (x--) { uint p = *src++; *dst++ = (p>>16)&0xFF; *dst++ = (p>>8)&0xFF; *dst++ = p&0xFF; }
    }
}


//-----------------------------------------------------------------------------
// KittyImage
//-----------------------------------------------------------------------------
KittyImage::KittyImage() : data(NULL), work(NULL), id(0), flags(KITTY_HIDDEN),
						   width(0), height(0), size(0), seq(0), padding(0), 
						   reserved(0), x(-1), y(-1), zstream(NULL)  { }

// destructor
KittyImage::~KittyImage()  { Release(); }

// Release
void KittyImage::Release()
{
	if( zstream != NULL ) 
	{
		deflateEnd(zstream);
		zstream = NULL;
	}

	if( !(flags & KITTY_EXTERNAL) )
		SAFE_FREE(data);

	SAFE_FREE(work);
}

// Alloc
bool KittyImage::Alloc(uint width, uint height)
{
	return Alloc(width, height, 0, KITTY_RGB | KITTY_COMPRESSION_FAST);
}

// Alloc
bool KittyImage::Alloc(uint width, uint height, uint flags)
{
	return Alloc(width, height, 0, flags);
}

// Alloc
bool KittyImage::Alloc(uint width, uint height, uint size, uint flags)
{
	if( !(flags & KITTY_RGB || flags & KITTY_RGBA || flags & KITTY_PNG) ) {
		LogError("KittyImage - must specify one of the image format flags (ex. KITTY_RGB)");
		return false;
	}

	if( !width || !height ) {
		LogError("KittyImage - invalid width/height dimensions (%ux%u)", width, height);
		return false;
	}

	// calculate stride + padding
	reserved = (flags & KITTY_PNG) ? size * 2 : kitty_size(width, height, flags);

	if( flags & KITTY_PNG ) 
	{
		if( !size ) {
			LogError("KittyImage - must provide encoded size in bytes when using KITTY_PNG");
			return false;
		}
	}
	else {
		if( !size )
			size = reserved;
		else if( size > reserved ) // RGBA packing (24/32-bit)
			padding = (size - reserved) / (width * height);
		else if( size < reserved ) {
			LogError("KittyImage - smaller than expected size of %u bytes for %ux%u image (expected at least %u bytes)", size, width, height, reserved);
			return false;
		}
	}

	// reserve workspace
	uint workspace = (padding > 0) ? reserved : 0;

	if( flags & KITTY_COMPRESSION_FAST || flags & KITTY_COMPRESSION_BEST ) 
	{
		zstream = new z_stream_s();
		LogVerbose("zlib version:  %s", zlibVersion());
		deflateInit(zstream, (flags & KITTY_COMPRESSION_FAST) ? Z_BEST_SPEED : Z_BEST_COMPRESSION);
		const uint zlen = deflateBound(zstream, reserved);
		workspace += zlen + base64_encode_size(zlen) + 1;
		zstream->avail_in = reserved;
		zstream->avail_out = zlen;
	}
	else {
		workspace += base64_encode_size(reserved) + 1; // +1 for <ESC><BS>
	}

	// allocate buffers
	work = (uint8_t*)malloc(workspace);

	if( !work ) {
		LogError("KittyImage - failed to allocate %u bytes for %ux%u image workspace", workspace, width, height);
		return false;
	}

	if( !(flags & KITTY_EXTERNAL) && !data ) // data may already be allocated 
	{ 
		data = (uint8_t*)malloc(size);

		if( !data ) {
			LogError("KittyImage - failed to allocate %u bytes for %ux%u image", size, width, height);
			return false;
		} 
	}

	// stream offsets
	if( zstream != NULL ) 
	{	
		if( padding > 0 ) {
			zstream->next_in = work;
			zstream->next_out = work + reserved;
		}
		else {
			zstream->next_in = data;
			zstream->next_out = work;
		}
	}

	// assign unique ID
	if( !id ) {
		KITTY_IMAGE_ID_COUNT += 2;
		id = KITTY_IMAGE_ID_COUNT;
	}

	this->size = size;
	this->flags = flags | (this->flags & KITTY_HIDDEN);
	this->width = width;
	this->height = height;
	
	return true;
}

// Map
bool KittyImage::Map(Image* img, uint flags)
{
	if( img->flags & IMAGE_PNG )
		flags |= KITTY_PNG;
	else if( img->flags & IMAGE_RGBA )
		flags |= KITTY_RGBA;
	else if( img->flags & IMAGE_RGB )
		flags |= KITTY_RGB;

	uint8_t* data = img->data;
	uint32_t size = img->size;
	
	if( flags & KITTY_PNG ) {
		if( (size = img->Encode(&data)) <= 0 )
			return false;
	}

	return Map(data, img->width, img->height, size, flags);
}

// Map
bool KittyImage::Map(uint8_t* img, uint width, uint height, uint flags)
{
	return Map(img, width, height, 0, flags);
}

// Map
bool KittyImage::Map(uint8_t* img, uint w, uint h, uint length, uint flags_)
{
	flags |= KITTY_EXTERNAL | KITTY_FLUSH | flags_;
	data = img;

	if( !work ) {
		return Alloc(w, h, length, flags);
	}
	else if( flags & KITTY_PNG ) {
		if( length > reserved ) {
			LogDebug("KittyImage - PNG exceeded reserved capacity (re-allocating %u bytes)", length);
			Release();
			return Alloc(w, h, length, flags);
		} else {
			size=length; width=w; height=h;
		}
	}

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

	data = loadImage(path, width, height, channels);

	if( !data )
		return false;

	if( !Alloc(width, height, width * height * channels, flags | KITTY_FLUSH) )
		return false;

	return true;
}

// Display
bool KittyImage::Display(int cx, int cy, uint flags_)
{
	x = cx; y = cy; flags |= flags_;

	// upload if needed
	if( flags & KITTY_FLUSH )
		return Flush();

	// move coordinates
	char str[48];

	const int len = snprintf(str, sizeof(str), "\x1B[%d;%dH\x1B_Ga=p,q=1,i=%u,p=%u%s;", y+1, x+1, id+seq, id+seq, kitty_z_index(flags));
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

// Display
bool KittyImage::Display(const int2& pos, uint flags)
{
	return Display(pos.x, pos.y, flags);
}

// Hide
bool KittyImage::Hide()
{
	char str[32];
	
	const int len = snprintf(str, sizeof(str), "\x1B_Ga=d,d=I,i=%i\x1B\\", id+seq);
	const ssize_t res = write(STDOUT_FILENO, str, len);

	if( res < 0 ) {
		LogError("KittyImage - failed to send request to remove image %i (errno %i - %s)", id, errno, strerror(errno));
		return false;
	}
	else if( res < len ) {
		LogError("KittyImage - only sent %li of %i bytes from request to remove image %i", res, len, id);
		return false;
	}

	flags |= KITTY_HIDDEN | KITTY_FLUSH; // re-upload on display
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
		in_size = kitty_size(width, height, flags);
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
	uint8_t* b64_data = (in_data != data) ? in_data + in_size : work;
	uint32_t b64_size = base64_encode_size(in_size);
	const ssize_t res = base64_encode(in_data, in_size, b64_data, b64_size);

	if( res < 0 ) {
		LogError("KittyImage - failed to base64 encode %u bytes (%li)", in_size, res);
		return false;
	}

	b64_size -= 1;  // skip transmission of NULL terminator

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
	const uint  nseq = (seq + 1) % 2;

	char header[192];

	snprintf(header, sizeof(header), "\x1B[%d;%dH\x1B_Ga=T,q=1,f=%u,i=%u,p=%u,s=%u,v=%u,S=%u,m=%u%s%s;",
			 y+1, x+1, (flags & KITTY_PNG) ? 100 : kitty_channels(flags) * 8, id+nseq, id, 
			 width, height, (padding > 0) ? kitty_size(width, height, flags) : size,
			 b64_size > KITTY_CHUNK_SIZE ? 1 : 0, zstream ? ",o=z" : "", kitty_z_index(flags));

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

	// double buffering (hide)
	char hide[64];
	snprintf(hide, sizeof(hide), "\x1B_Ga=d,d=I,i=%i\x1B\\", id+seq);
	iov[iov_count].iov_base = hide;
	iov[iov_count++].iov_len = strlen(hide);

	// write buffers to stdout
	const ssize_t iov_sent = writev(STDOUT_FILENO, iov, iov_count);

	if( iov_sent < 0 ) {
		LogError("KittyImage - failed to send %u byte encoding for %ux%u image (errno %i - %s)", b64_size, width, height, errno, strerror(errno));
		return false;
	}
	else if( iov_sent < b64_size ) {
		LogError("KittyImage - sent less bytes than expected for encoded %ux%u image (%li vs %u)", width, height, iov_sent, b64_size);
		return false;
	}

	flags &= ~(KITTY_FLUSH | KITTY_HIDDEN);
	seq = nseq;

	return true;
}

} // namespace ion

