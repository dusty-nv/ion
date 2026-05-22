/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IO_STREAM_H__
#define __ION_IO_STREAM_H__

#include <ion/config.h>


namespace ion
{

/**
 * Input/output buffers for cached I/O operations
 */
template<typename T=char, size_t Capacity=16384>
class StreamIO
{
public:
	inline StreamIO(int inputFD=fileno(stdin), int outputFD=fileno(stdout));

	// read/write ops
	inline ssize_t Read(int timeout=-1, T* data=NULL, size_t size=0);
	inline ssize_t Write(const T* data=NULL, size_t size=0);
	inline ssize_t Flush();

	// buffered output
	inline ssize_t put(const T& c, size_t repeat=1);
	inline ssize_t puts(const T* data, size_t size=0, size_t repeat=1);
	inline ssize_t print(const char* fmt, ...);

protected:
	// input
	int    inputFD;
	size_t inputStart;
	size_t inputEnd;
	T      inputBuffer[Capacity];

	// output
	int    outputFD;
	size_t outputStart;
	size_t outputEnd;
	T      outputBuffer[Capacity];
};

} // namespace ion

#include <ion/io_stream.hpp>

#endif

