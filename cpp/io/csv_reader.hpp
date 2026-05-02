/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_CSV_READER_HPP_
#define __ION_CSV_READER_HPP_

#include <ion/csv_reader.h>


namespace ion
{

// toInt()
inline bool csvData::toInt( int* value ) const
{
	char* e;
	errno = 0;

	const int x = strtol(string.c_str(), &e, 0);

	if( *e != '\0' || errno != 0 )
		return false;

	if( value != NULL )
		*value = x;

	return true;
}

// toFloat()
inline bool csvData::toFloat( float* value ) const
{
	char* e;
	errno = 0;

	const float x = strtof(string.c_str(), &e);

	if( *e != '\0' || errno != 0 )
		return false;

	if( value != NULL )
		*value = x;

	return true;
}

// toDouble()
inline bool csvData::toDouble( double* value ) const
{
	char* e;
	errno = 0;

	const float x = strtof(string.c_str(), &e);

	if( *e != '\0' || errno != 0 )
		return false;

	if( value != NULL )
		*value = x;

	return true;
}

// toInt()
inline int csvData::toInt( bool* valid ) const			
{ 
	int x=0; 
	const bool v=toInt(&x); 

	if( valid != NULL ) 
		*valid=v;

	return x; 
}

// toFloat()
inline float csvData::toFloat( bool* valid ) const		
{ 
	float x=0.0f; 
	const bool v=toFloat(&x); 

	if( valid != NULL ) 
		*valid=v; 

	return x; 
}

// toDouble()
inline double csvData::toDouble( bool* valid ) const		
{ 
	double x=0.0f; 
	const bool v=toDouble(&x); 

	if( valid != NULL ) 
		*valid=v; 

	return x; 
}

// operator >>
inline std::istream& operator >> (std::istream& in, csvData& obj)
{
	in >> obj.string;
	return in;
}

// operator <<
inline std::ostream& operator << (std::ostream& out, const csvData& obj)
{
	out << obj.string;
	return out;
}

// Parse()
inline std::vector<csvData> csvData::Parse( const char* str, const char* delimiters ) 
{
	std::vector<csvData> tokens;
	Parse(tokens, str, delimiters);
	return tokens;
}


//-------------------------------------------------------------------------------------
// isOpen
inline bool csvReader::IsOpen() const
{
	return mFile != NULL;
}

// isClosed
inline bool csvReader::IsClosed() const
{
	return !IsOpen();
}

// read
inline std::vector<csvData> csvReader::Read()
{
	return Read(mDelimiters.c_str());
}

// read
inline std::vector<csvData> csvReader::Read( const char* delimiters )
{
	std::vector<csvData> tokens;
	Read(tokens, delimiters);
	return tokens;
}

// read
inline bool csvReader::Read( std::vector<csvData>& data )
{
	return Read(data, mDelimiters.c_str());
}

// SetDelimiters
inline void csvReader::SetDelimiters( const char* delimiters )
{
	mDelimiters = delimiters;
}

// GetDelimiters
inline const char* csvReader::GetDelimiters() const
{
	return mDelimiters.c_str();
}

// GetFilename
inline const char* csvReader::GetFilename() const
{
	return mFilename.c_str();
}

} // namespace ion

#endif

