/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include "ion/csv_reader.h"
#include "ion/logging.h"

#include <string.h>


namespace ion
{

// constructor
csvReader::csvReader( const char* filename, const char* delimiters ) : mFile(NULL)
{
	if( !filename || !delimiters )
		return;

	mFile = fopen(filename, "r");

	if( !mFile )
	{
		LogError("csvReader failed to open file %s (errno %i - %s)", filename, errno, strerror(errno));
		return;
	}

	mFilename = filename;
	mDelimiters = delimiters;
}

// destructor
csvReader::~csvReader()
{
	Close();
}

	
// open
csvReader* csvReader::Open( const char* filename, const char* delimiters )
{
	if( !filename || !delimiters )
		return NULL;

	csvReader* csv = new csvReader(filename, delimiters);

	if( !csv->IsOpen() )
	{
		delete csv;
		return NULL;
	}

	return csv;
}

// close
void csvReader::Close()
{
	if( IsClosed() )
		return;

	fclose(mFile);
	mFile = NULL;
}

// read
bool csvReader::Read( std::vector<csvData>& data, const char* delimiters )
{
	if( IsClosed() )
		return false;

	// read the next line
	char str[MaxLineLength];

	if( fgets(str, sizeof(str), mFile) == NULL )
	{
		if( ferror(mFile) )
			LogError("csvReader error reading file %s (errno %i - %s)", mFilename.c_str(), errno, strerror(errno));

		Close();
		return false;
	}

	// check if EOF was reached
	if( feof(mFile) == EOF )
		Close();

	// disregard comments
	if( str[0] == '#' )
		return Read(data, delimiters);

	return csvData::Parse(data, str, delimiters);
}

// Parse
bool csvData::Parse( std::vector<csvData>& tokens, const char* str, const char* delimiters )
{
	if( !str || !delimiters )
		return false;

	tokens.clear();

	const size_t str_length = strlen(str);
	char* str_tokens = (char*)malloc(str_length + 1);

	if( !str_tokens )
		return false;

	strcpy(str_tokens, str);

	if( str_tokens[str_length] == '\n' )
		str_tokens[str_length] = '\0';

	if( str_tokens[str_length-1] == '\n' )
		str_tokens[str_length-1] = '\0';

	char* token = strtok(str_tokens, delimiters);

	while( token != NULL )
	{
		tokens.push_back(token);
		token = strtok(NULL, delimiters);
	}

	free(str_tokens);
	return tokens.size() > 0;
}

} // namespace ion
