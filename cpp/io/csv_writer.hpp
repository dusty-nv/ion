/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CSV_WRITER_HPP_
#define __ION_CSV_WRITER_HPP_

#include <ion/csv_writer.h>

namespace ion
{

// close
inline void csvWriter::Close()
{
	if( IsClosed() )
		return;

	Flush();
	mFile.close();
}

// flush
inline void csvWriter::Flush()
{
	mFile.flush();
}

// isOpen
inline bool csvWriter::IsOpen() const
{
	return mFile.is_open();
}

// isClosed
inline bool csvWriter::IsClosed() const
{
	return !IsOpen();
}

// EndLine
inline void csvWriter::EndLine()
{
	mFile << std::endl;
	mNewLine = true;
}

// Write
template<typename T>
inline csvWriter& csvWriter::Write( const T& value )
{
	if( !mNewLine )
		mFile << mDelimiter;
	else
		mNewLine = false;

	mFile << value;
	return *this;
}

// Write
template<typename T, typename... Args>
inline csvWriter& csvWriter::Write( const T& value, const Args&... args )
{
	Write(value);
	Write(args...);
	return *this;
}

// WriteLine
template<typename T, typename... Args>
inline csvWriter& csvWriter::WriteLine( const T& value, const Args&... args )
{
	Write(value);
	Write(args...);
	EndLine();
	return *this;
}

// stream insertion
template<typename T>
inline csvWriter& csvWriter::operator << ( const T& value )
{
	return Write(value);
}

// stream manipulator
inline csvWriter& csvWriter::operator << ( csvWriter& (*value)(csvWriter&) )
{
	return value(*this);
}

// SetDelimiter
inline void csvWriter::SetDelimiter( const char* delimiter )
{
	mDelimiter = delimiter;
}

// GetDelimiter
inline const char* csvWriter::GetDelimiter() const
{
	return mDelimiter.c_str();
}

// GetFilename
inline const char* csvWriter::GetFilename() const
{
	return mFilename.c_str();
}

//----------------------------------------------------------------
namespace csv
{

// endl
static inline csvWriter& endl( csvWriter& file )
{
    file.EndLine();
    return file;
}

// flush
static inline csvWriter& flush( csvWriter& file )
{
    file.Flush();
    return file;
}

} // namespace csv
} // namespace ion

#endif

