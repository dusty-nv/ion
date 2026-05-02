/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CSV_WRITER_H_
#define __ION_CSV_WRITER_H_

#include <iostream>
#include <fstream>

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include <string>
#include <vector>
#include <iostream>


namespace ion
{

/**
 * Write a CSV file to disk from templated data values.
 * @ingroup csv
 */
class csvWriter
{
public:
	// constructor/destructor
	csvWriter( const char* filename, const char* delimiter=", " );
	~csvWriter();

	// open
	static csvWriter* Open( const char* filename, const char* delimiter=", " );

	// close/flush
	inline void Close();
	inline void Flush();

	// is open or closed
	inline bool IsOpen() const;
	inline bool IsClosed() const;

	// end the current line
	inline void EndLine();
	
	// write value
	template<typename T>
	inline csvWriter& Write( const T& value );

	// write values
	template<typename T, typename... Args>
	inline csvWriter& Write( const T& value, const Args&... args );

	// write values and end the line
	template<typename T, typename... Args>
	inline csvWriter& WriteLine( const T& value, const Args&... args );

	// stream insertion
	template<typename T>
	inline csvWriter& operator << ( const T& value );

	// stream manipulators
	inline csvWriter& operator << ( csvWriter& (*value)(csvWriter&) );

	// set default delimiter
	inline void SetDelimiter( const char* delimiters );

	// retrieve default delimiter
	inline const char* GetDelimiter() const;

	// retrieve the filename
	inline const char* GetFilename() const;

private:
	std::ofstream mFile;
	std::string   mFilename;
	std::string   mDelimiter;
	bool          mNewLine;
};


/**
 * CSV stream manipulators
 * @ingroup csv
 */
namespace csv
{
	inline static csvWriter& endl( csvWriter& file );
	inline static csvWriter& flush( csvWriter& file );
}

} // namespace ion

// inline functions
#include <ion/csv_writer.hpp>

#endif

