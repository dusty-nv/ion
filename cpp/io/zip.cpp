/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/zip.h>
#include <ion/logging.h>

#include <zlib.h>
#include <stdio.h>
#include <string.h>


namespace ion
{

// gzip_compress
size_t gzip_compress(uint8_t* src, size_t size, string_view dst, int level)
{
    gzFile gz = gzopen(dst.data(), "wb");

    if( !gz ) { 
        LogError("Failed to open file for writing compressed output to:  %s", dst.data());
        return 0; 
    }

    gzsetparams(gz, level, Z_DEFAULT_STRATEGY);

    const size_t res = gzwrite(gz, src, size);

    if( res != size ) { 
        LogError("Partial compression failure - only read %zu of %zu input bytes when writing %s", res, size, dst.data());
        gzclose(gz);
        return 0;
    }

	return res;
}

// gzip_compress
size_t gzip_compress(string_view src, string_view dst, int level)
{
    FILE* in = fopen(src.data(), "rb");

    if( !in ) {
        LogError("Failed to open file for reading compression input from:  %s  (errno %i - %s)", src.data(), errno, strerror(errno));
        return 0;
    }

    gzFile gz = gzopen(dst.data(), "wb");

    if( !gz ) { 
        LogError("Failed to open file for writing compressed output to:  %s", dst.data());
        fclose(in); 
        return 0; 
    }

    gzsetparams(gz, level, Z_DEFAULT_STRATEGY);

    unsigned char buf[16384];
    ssize_t bytes=0, total=0;

    while( (bytes = fread(buf, 1, sizeof(buf), in)) > 0 ) 
	{
		const size_t res = gzwrite(gz, buf, bytes);
		total += res;

        if( res != bytes ) { 
			LogError("Partial compression failure - only read %zu bytes from %s when writing %s", total, src.data(), dst.data());
			gzclose(gz);
			fclose(in);
			return 0;
		}
    }
	
    gzclose(gz);
    fclose(in);
    return total;
}

// gzip_decompress
size_t gzip_decompress(string_view src, string_view dst)
{
	gzFile gz = gzopen(src.data(), "rb");
    
	if( !gz ) {
		LogError("Failed to open file for reading compressed input from:  %s", src.data());
		return 0;
	}

    FILE* out = fopen(dst.data(), "wb");

    if( !out ) { 
		LogError("Failed to open file for writing decompressed output to:  %s  (errno %i - %s)", dst.data(), errno, strerror(errno));
		gzclose(gz); 
		return 0;
	}

    unsigned char buf[16384];
    size_t total=0;

    while(true) 
	{
		const int gr = gzread(gz, buf, sizeof(buf));

		if( gr < 0 ) {
			LogError("Decompression error after reading %zu bytes from:  %s", total, src.data());
			gzclose(gz);
			fclose(out);
			return 0;
		}
		
        if( !gr )
			break; // EOF

		const int fw = fwrite(buf, 1, gr, out);
		total += fw;

		if( fw != gr ) {
			LogError("Partial decompression failure - only wrote %zu bytes to %s when reinflating %s", total, dst.data(), src.data());
			gzclose(gz);
			fclose(out);
			return 0;
		}
        
		if( gr < sizeof(buf) )
			break; // EOF
    }

	gzclose(gz);
	fclose(out);
    return total;
}

// gzip_decompress
size_t gzip_decompress(string_view src, uint8_t** dst)
{
    FILE* f = fopen(src.data(), "rb");

    if( !f ) {
		LogError("Failed to open file for reading compressed input from:  %s  (errno %i - %s)", src.data(), errno, strerror(errno));
		return 0;
	}

    // Seek to last 4 bytes (gzip trailer: CRC32 (4) then ISIZE (4) for a single member;
    // but some implementations place CRC/ISIZE at the very end -- we read last 4 bytes
    if( fseek(f, -4, SEEK_END) != 0 ) { 
		LogError("Failed seeking to EOF for reading compressed input size from:  %s  (errno %i - %s)", src.data(), errno, strerror(errno));
		fclose(f); 
		return 0; 
	}

    uint8_t isize_le[4];
	const int isize_res = fread(isize_le, 1, 4, f);

	if( isize_res != 4 ) {
		LogError("Failed to read expected number of bytes for compressed file size from:  %s  (read %i vs 4 expected)", src.data(), isize_res);
		fclose(f); 
		return 0; 
	}

    fclose(f);

    // If the ISIZE field is 0 and the file may actually be empty, that's fine
    // But note: ISIZE is modulo 2^32; for files >= 4GB this value wraps
    const uint32_t isize = (uint32_t)isize_le[0]
                   		| ((uint32_t)isize_le[1] << 8)
                   		| ((uint32_t)isize_le[2] << 16)
                   		| ((uint32_t)isize_le[3] << 24);

    if( !isize ) {
        LogWarning("Compressed input had a size of 0 bytes in the gzip trailer:  %s", src.data());
        return 0;
    }

    // Allocate decompressed output buffer
    uint8_t* buf = (uint8_t*)malloc(isize);

    if( !buf ) {
        LogError("Failed to allocate %u bytes for decompressing:  %s", isize, src.data());
        return 0;
    }

    // Open gzip input stream
    gzFile gz = gzopen(src.data(), "rb");

    if( !gz ) {
        LogError("Failed to open gzip file stream for reading compressed input from:  %s", src.data());
        free(buf);
        return 0;
    }

    // Read into buffer. gzread returns number of bytes read; stop when total == alloc_size or EOF
    size_t total = 0;

    while( total < isize ) 
    {
        const int n = gzread(gz, buf + total, isize - total);

        if( n < 0 ) {
            int errnum = 0;
            const char* msg = gzerror(gz, &errnum);
            LogError("Failed to decompress %s after reading %zu bytes (errno %i - %s)", src.data(), total, errnum, msg);
            gzclose(gz);
            free(buf);
            return 0;
        }

        if( !n )
            break;

        total += n;
    }

    gzclose(gz);

    if( dst != NULL )
        *dst = buf;

	return total;
}

} // namespace ion


