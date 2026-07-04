/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_IMAGE_H_
#define __ION_KITTY_IMAGE_H_

#include <ion/kitty.h>
#include <ion/image.h>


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
	KITTY_PNG = (1<<1),
	KITTY_RGB = (1<<2),
	KITTY_RGBA = (1<<3),

	// Memory management
	KITTY_FLUSH = (1<<4),
	KITTY_HIDDEN = (1<<5),
	KITTY_EXTERNAL = (1<<6),
	
	// Z-index ordering
	KITTY_Z_ABOVE = (1<<7),
	KITTY_Z_BELOW = (1<<8),
	KITTY_Z_BOTTOM = (1<<9),
	
	// Compression Settings (zlib)
	KITTY_COMPRESSION_FAST = (1<<10),
	KITTY_COMPRESSION_BEST = (1<<11)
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
	bool Alloc(uint width, uint height, uint size, uint flags);

	bool Map(Image* img, uint flags=0);
	bool Map(uint8_t* data, uint width, uint height, uint flags);
	bool Map(uint8_t* data, uint width, uint height, uint size, uint flags);
	
	bool Load(string_view path, uint flags=0);
	bool Load(string_view path, uint width, uint height, uint flags=0);

	bool Display(int x, int y, uint flags=0);
	bool Display(const int2& pos, uint flags=0);
	
	bool Hide();
	bool Flush();
	void Release();
	
	inline bool Hidden() const  { return flags & KITTY_HIDDEN; }
	inline bool Visible() const { return !Hidden(); }
	
	uint8_t* data;
	uint8_t* work;

	uint size;
	uint width;
	uint height;
	uint padding;
	uint reserved;
	uint flags;
	uint seq;
	uint id;
    int  x,y;

	z_stream_s* zstream;
};

} // namespace ion

#endif

