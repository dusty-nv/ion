/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IO_STREAM_HPP_
#define __ION_IO_STREAM_HPP_

#include <ion/io_stream.h>

#include <unistd.h>
#include <string.h>
#include <cstdarg>
#include <poll.h>


namespace ion
{

//-----------------------------------------------------------------------------
// InputStream
//-----------------------------------------------------------------------------
inline InputStream::InputStream(size_t size) : InputStream(STDIN_FILENO, size)
{

}

inline InputStream::InputStream(int fd, size_t size) : fd(fd), start(0), end(0), capacity(size)
{
	buffer = (char*)malloc(capacity);

	if( !buffer )
		throw std::bad_alloc();
}

inline InputStream::~InputStream()
{
	SAFE_FREE(buffer);
}

inline void InputStream::consume(size_t size)
{
	start += size;
}

inline int InputStream::read(char** data, int timeout)
{
	if( !data )
		return -1;

	if( end >= capacity ) {
		if( start > 0 ) { // rotate or compact buffer if needed
			memmove(buffer, buffer + start, end - start); 
			end -= start; 
			start = 0; 
		}
		else { // buffer full, drop oldest bytes to avoid stall
			start = 0;
			end = 0;
		}
	}

	const ssize_t res = read(buffer + end, capacity - end, timeout);

	if( res <= 0 )
		return res;

	end += res;
	*data = buffer + start;

	return end - start; 
}

inline int InputStream::read(char* data, size_t size, int timeout)
{
	if( !data || !size )
		return -1;

	struct pollfd fds[1];
    memset(fds, 0, sizeof(fds));
    fds[0].fd = fd;
    fds[0].events = POLLIN;

	const int res = poll(fds, 1, timeout);

    if( res < 0 )
        return res;

    if( (fds[0].revents & POLLIN) == 0 )
        return 0; // timeout

    return ::read(fd, data, size);
}


//-----------------------------------------------------------------------------
// OutputStream
//-----------------------------------------------------------------------------
inline OutputStream::OutputStream(size_t size) : OutputStream(STDOUT_FILENO, size) 
{

}

inline OutputStream::OutputStream(int fd, size_t size) : fd(fd), end(0), capacity(size) 
{
	buffer = (char*)malloc(capacity);

	if( !buffer )
		throw std::bad_alloc();
}

inline OutputStream::~OutputStream()
{
	SAFE_FREE(buffer);
}

inline int OutputStream::write(const char* data, size_t size)
{
	if( !data ) {
		data = buffer;

		if( !size )
			size = end;
	}
	else if( !size ) {
		size = strlen(data);
	}

	if( !size )
		return 0;

	size_t written = 0;

    while( written < size )
    {
        const ssize_t res = ::write(fd, data + written, size - written);

        if( res < 0 )
			return res;

        written += res;
    }

	return written;
}

inline int OutputStream::flush()
{
	const int res = write();

	if( res < 0 )
		return res;

	end = 0;
	return res;
}

inline int OutputStream::put(const char c, size_t repeat)
{
	if( end + repeat >= capacity )
		flush();

	for( size_t n=0; n < repeat; n++ )
		buffer[end++] = c;

	return repeat;
}

inline int OutputStream::puts(const char* data, size_t size, size_t repeat)
{
	if( !data )
		return 0;

	if( !size ) {
		size = strlen(data);
		if( !size ) return 0;
	}

	const size_t total_size = size * repeat;

	if( end + total_size >= capacity )
		flush();

	for( size_t n=0; n < repeat; n++ ) {
		memcpy(buffer + end, data, size);
		end += size;
	}

	return total_size;
}

inline int OutputStream::print(const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	const int res = printv(fmt, args);
	va_end(args);
	return res;
}

inline int OutputStream::printv(const char* fmt, va_list& args)
{
	while(true)
	{
		const int res = vsnprintf(
			buffer + end, 
			sizeof(buffer) - end, 
			fmt, args
		);

		if( res <= 0 )
			return res;

		if( end + res < capacity ) {
			end += res;
			return res;
		}
		else {
			flush(); // partial write
			continue;
		}
	}
}


//-----------------------------------------------------------------------------
// StreamIO
//-----------------------------------------------------------------------------
/*template<typename T=char, size_t Capacity=16384>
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

template<typename T, size_t C>
inline StreamIO<T,C>::StreamIO(int inFD, int outFD) : 
		inputFD(inFD), outputFD(outFD),
		inputStart(0), inputEnd(0),
		outputStart(0), outputEnd(0)
{
	memset(inputBuffer, 0, sizeof(inputBuffer));
	memset(outputBuffer, 0, sizeof(outputBuffer));
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::put(const T& c, size_t repeat)
{
	if( outputEnd + repeat >= sizeof(outputBuffer) )
		Flush();

	for( size_t n=0; n < repeat; n++ )
		outputBuffer[outputEnd++] = c;

	return repeat;
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::putw(wchar_t c, size_t repeat)
{
	char* output = outputBuffer + outputEnd;
	const size_t size = wcrtomb(output, c, NULL);
	const size_t tlen = size * repeat;

	if( outputEnd + tlen >= sizeof(outputBuffer) )
		Flush();

	for( size_t n=1; n < repeat; n++ ) {
		output += size;
		memcpy(output, output-size, size);
	}

	outputEnd += tlen;
	return repeat;
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::puts(const T* data, size_t size, size_t repeat)
{
	if( !data )
		return 0;

	if( !size ) {
		size = strlen(data);
		if( !size ) return 0;
	}

	const size_t total_size = size * repeat;

	if( outputEnd + total_size >= sizeof(outputBuffer) )
		Flush();

	for( size_t n=0; n < repeat; n++ ) {
		memcpy(outputBuffer + outputEnd, data, size);
		outputEnd += size;
	}

	return total_size;
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::print(const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);

	while(true)
	{
		const int res = vsnprintf(
			outputBuffer + outputEnd, 
			sizeof(outputBuffer) - outputEnd, 
			fmt, args
		);

		if( res <= 0 )
			return res;

		if( outputEnd + res < sizeof(outputBuffer) ) {
			outputEnd += res;
			return res;
		}
		else {
			Flush(); // partial write
			continue;
		}
	}
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::Flush()
{
	const ssize_t res = Write();

	if( res < 0 )
		return res;

	outputStart = 0;
	outputEnd = 0;

	return res;
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::Write(const T* data, size_t size)
{
	if( !data ) {
		data = outputBuffer + outputStart;

		if( !size )
			size = outputEnd - outputStart;
	}
	else if( !size ) {
		size = strlen(data);
	}

	if( !size )
		return 0;

	size_t written = 0;

    while( written < size )
    {
        const ssize_t res = ::write(outputFD, ((uint8_t*)data) + written, size - written);

        if( res < 0 )
			return res;

        written += res;
    }

	return written;
}

template<typename T, size_t C>
inline ssize_t StreamIO<T,C>::Read(int timeout, T* data, size_t size)
{
	const bool internal = !data;

	if( internal ) {
		if( inputEnd == sizeof(inputBuffer) ) {
			if( inputStart > 0 ) { // rotate or compact buffer if needed
				memmove(inputBuffer, inputBuffer + inputStart, inputEnd - inputStart); 
				inputEnd -= inputStart; 
				inputStart = 0; 
			}
			else { // buffer full, drop oldest bytes to avoid stall
				inputStart = 0;
				inputEnd = 0;
			}
		}

		data = inputBuffer + inputEnd;

		if( !size )
			size = sizeof(inputBuffer) - inputEnd;
	}
	else if( !size ) {
		return 0;
	}

	struct pollfd fds[1];
    memset(fds, 0, sizeof(fds));
    fds[0].fd = inputFD;
    fds[0].events = POLLIN;

	const int res = poll(fds, 1, timeout);

    if( res < 0 )
        return res;

    if( (fds[0].revents & POLLIN) == 0 )
        return 0; // timeout

    const ssize_t rcvd = ::read(inputFD, data, size);

	if( rcvd <= 0 )
		return rcvd;

	if( internal )
		inputEnd += rcvd;

	return rcvd;
}*/

} // namespace ion

#endif

