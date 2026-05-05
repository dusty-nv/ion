/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include "ion/logging.h"
#include <strings.h>


namespace ion
{

// set default logging options
LogLevel Log::mLevel = LOG_DEFAULT;
string Log::mFilename = "stdout";
FILE* Log::mFile = stdout;


// SetFile
void Log::SetFile( FILE* file )
{
	if( !file || mFile == file )
		return;

	mFile = file;

	if( mFile == stdout )
		mFilename = "stdout";
	else if( mFile == stderr )
		mFilename = "stderr";
	else
		return;

	// disable buffering so that the post-newline color resets are used (https://stackoverflow.com/a/1716621)
	setbuf(stdout, NULL);
}

// SetFilename
void Log::SetFile( const char* filename )
{
	if( !filename )
		return;

	if( strcasecmp(filename, "stdout") == 0 )
		SetFile(stdout);
	else if( strcasecmp(filename, "stderr") == 0 )
		SetFile(stderr);
	else
	{
		if( strcasecmp(filename, mFilename.c_str()) == 0 )
			return;

		FILE* file = fopen(filename, "w"); 

		if( file != NULL )
		{
			SetFile(file);
			mFilename = filename;
		}
		else
		{
			LogError("failed to open '%s' for logging\n", filename);
			return;
		}
	}	
}

// GetLevels
std::vector<std::string> Log::GetLevels()
{
	std::vector<std::string> levels;

	for( int i=0; i <= LOG_DEBUG; i++ )
		levels.emplace_back(LevelToStr((LogLevel)i));

	return levels;
}

// LevelToStr
const char* Log::LevelToStr( LogLevel level )
{
	switch(level)
	{
		case LOG_SILENT:    return "silent";
		case LOG_ERROR:     return "error";
		case LOG_WARNING:   return "warning";
		case LOG_SUCCESS:   return "success";
		case LOG_INFO:      return "info";
		case LOG_VERBOSE:   return "verbose";
		case LOG_DEBUG:     return "debug";
	}

	return "default";
}

// LevelFromStr
LogLevel Log::LevelFromStr( const char* str )
{
	if( !str )
		return LOG_DEFAULT;

	for( int n=0; n <= LOG_DEBUG; n++ )
	{
		const LogLevel level = (LogLevel)n;

		if( strcasecmp(str, LevelToStr(level)) == 0 )
			return level;
	}

	if( strcasecmp(str, "disable") == 0 || strcasecmp(str, "disabled") == 0 || strcasecmp(str, "none") == 0 )
		return LOG_SILENT;

	return LOG_DEFAULT;
}

} // namespace ion

