/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include "ion/csv_writer.h"
#include "ion/logging.h"

#include <string.h>


namespace ion
{

// constructor
csvWriter::csvWriter( const char* filename, const char* delimiter )
{
	if( !filename || !delimiter )
		return;

	mFile.open(filename);

	if( !IsOpen() )
	{
		LogError("csvWriter -- failed to open file %s\n", filename);
		return;
	}

	mFilename  = filename;
	mDelimiter = delimiter;
	mNewLine   = true;
}


// destructor
csvWriter::~csvWriter()
{
	Close();
}

	
// open
csvWriter* csvWriter::Open( const char* filename, const char* delimiter )
{
	if( !filename || !delimiter )
		return NULL;

	csvWriter* csv = new csvWriter(filename, delimiter);

	if( !csv->IsOpen() )
	{
		delete csv;
		return NULL;
	}

	return csv;
}

} // namespace ion
