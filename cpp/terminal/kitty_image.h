/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_IMAGE_H_
#define __ION_KITTY_IMAGE_H_

#include <ion/kitty.h>


// Forward declarations
struct z_stream_s;


namespace ion::kitty
{
	
/**
 * Kitty image flags
 */
enum KittyFlags
{
	// Image Formats
	KITTY_RGB  = (1<<1),
	KITTY_RGBA = (1<<2),
	KITTY_BGR  = (1<<3),
	KITTY_BGRA = (1<<4),

	// Upload/Redraw
	KITTY_FLUSH  = (1<<5),
	KITTY_REDRAW = (1<<6),

	// Compression Settings (zlib)
	KITTY_COMPRESSION_FAST = (1<<7),
	KITTY_COMPRESSION_BEST = (1<<8)
};

/**
 * Image that can be displayed in terminal using Kitty Graphics Protocol from:
 *   https://sw.kovidgoyal.net/kitty/graphics-protocol/#control-data-reference
 */
class KittyImage
{
public:
	KittyImage();
	~KittyImage();

	bool Alloc(uint width, uint height);
	bool Alloc(uint width, uint height, uint flags);
	bool Alloc(uint width, uint height, uint stride, uint flags);

	bool Load(string_view path, uint flags=0);
	bool Load(string_view path, uint width, uint height, uint flags=0);

	bool Display(int x, int y, uint flags=0);
	bool Remove();
	bool Flush();

	uint8_t* data;
	uint8_t* work;
	uint32_t size;
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t padding;
	uint32_t flags;
	uint32_t id;
    int32_t  x,y;

	z_stream_s* zstream;
};

} // namespace ion

#endif

