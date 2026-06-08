/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_ZIP_H__
#define __ION_ZIP_H__

#include <ion/config.h>

namespace ion
{

/**
 * Compress `src` buffer with the given size and write it to the .gz file
 * at the `dst` path using zlib deflation levels 1-9 (by default level 6)
 * @returns the number of uncompressed bytes written, or 0 on an error.
 */
size_t gzip_compress(uint8_t* src, size_t size, string_view dst, int level=6);

/**
 * Compress the file located at `src` path to the .gz file at `dst` path.
 * The compression levels available are 1-9, with 1 being the fastest/largest
 * and 9 being the slowest/smallest (the default level of 6 is an optimal mix)
 *
 * @returns the number of uncompressed bytes written, or 0 on an error.
 */
size_t gzip_compress(string_view src, string_view dst, int level=6);

/**
 * Decompress a .gz file located at the `src` path into the file at `dst` path.
 *
 * @returns the decompressed size in bytes of the dst file that was written,
 *          or 0 if an error occurred during I/O or CRC checksum validation.
 */
size_t gzip_decompress(string_view src, string_view dst);

/**
 * Decompress a .gz file located at the `src` path on disk into a memory buffer 
 * that it allocates and sets the `dst` pointer to. The application is responsible
 * for releasing this memory with free() when it has finished referencing it.
 *
 * @returns the decompressed size in bytes of the dst buffer that was allocated,
 *          or 0 if an error occurred during I/O or CRC checksum validation.
 */
size_t gzip_decompress(string_view src, uint8_t** dst);

} // namespace ion

#endif

