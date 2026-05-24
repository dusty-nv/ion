/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IO_STREAM_H__
#define __ION_IO_STREAM_H__

#include <ion/config.h>


namespace ion
{

/**
 * Buffered input stream for read caching, using a rotating
 * ringbuffer for incremental parsing of incoming messages.
 *
 * Reads will poll the input for the arrival of new data
 * and wait up to the specified timeout (in milliseconds)
 */
class InputStream
{
public:
	inline InputStream(size_t capacity=4096);
	inline InputStream(int fd, size_t capacity);
	inline ~InputStream();

	// advance starting position
	inline void consume(size_t size);

	// read into internal or external buffer
	inline int read(char** data, int timeout=-1);
	inline int read(char* data, size_t size, int timeout=-1);

private:
	int    fd;
	size_t start;
	size_t end;
	size_t capacity;
	char*  buffer;
};


/**
 * Buffered output stream with cached write operations, typically
 * used for lock-free concurrent I/O and batched output to files,
 * pipes, sockets, or the terminal (by default using stdout)
 *
 * @note the default capacity of 4096 bytes is guaranteed to be
 *       atomic, but larger may be split across multiple writes.
 */
class OutputStream
{
public:
	inline OutputStream(size_t capacity=4096);
	inline OutputStream(int fd, size_t capacity);
	inline ~OutputStream();

	// write ops
	inline int write(const char* data=NULL, size_t size=0);
	inline int flush();

	// buffered output
	inline int put(const char c, size_t repeat=1);
	inline int puts(const char* data, size_t size=0, size_t repeat=1);

	// string formatting
	inline int print(const char* fmt, ...);
	inline int printv(const char* fmt, va_list& args);

private:
	int    fd;
	size_t end;
	size_t capacity;
	char*  buffer;
};

} // namespace ion

#include <ion/io_stream.hpp>

#endif

