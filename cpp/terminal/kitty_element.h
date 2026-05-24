/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_ELEMENT_H__
#define __ION_KITTY_ELEMENT_H__

#include <ion/io_stream.h>
#include <ion/vector.h>


namespace ion::kitty
{

using namespace ion::vectors;


/**
 * Base class for TUI elements or widgets that render output
 * into a text buffer streamed to the terminal.
 */
class KittyElement
{
public:
	inline KittyElement();
	inline ~KittyElement();

	// cursor control
	inline int to(int x, int y);	// absolute
	inline int move(int x, int y);	// relative

	// erase contents
	inline int erase(int columns);
	inline int erase(int x, int y, int c);

	inline int eraseAfter();
	inline int eraseAfter(int x, int y);

	inline int eraseBefore();
	inline int eraseBefore(int x, int y);

	// string output
	inline int put(const char c, size_t repeat=1);
	inline int put(int x, int y, const char c, size_t repeat=1);

	inline int puts(const char* data, size_t size=0, size_t repeat=1);
	inline int puts(int x, int y, const char* data, size_t size=0, size_t repeat=1);

	inline int print(const char* fmt, ...);
	inline int print(int x, int y, const char* fmt, ...);

	// immediate mode
	inline int write(const char* data=NULL, size_t size=0);
	inline int flush();

	// output stream
	inline OutputStream* outputStream();

	inline void setOutputStream(size_t capacity);
	inline void setOutputStream(OutputStream* stream, bool owner=false);
	
private:
	OutputStream* stream;
	bool streamOwner;
};

} // namespace ion

#endif

