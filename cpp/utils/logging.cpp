/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include "logging.h"
#include <strings.h>


// set default logging options
Log::Level Log::mLevel = Log::DEFAULT;
FILE* Log::mFile = stdout;
std::string Log::mFilename = "stdout";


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

	for( int i=0; i <= Log::DEBUG; i++ )
		levels.emplace_back(LevelToStr((Log::Level)i));

	return levels;
}


// LevelToStr
const char* Log::LevelToStr( Log::Level level )
{
	switch(level)
	{
		case SILENT:    return "silent";
		case ERROR:     return "error";
		case WARNING:   return "warning";
		case SUCCESS:   return "success";
		case INFO:      return "info";
		case VERBOSE:   return "verbose";
		case DEBUG:     return "debug";
	}

	return "default";
}


// LevelFromStr
Log::Level Log::LevelFromStr( const char* str )
{
	if( !str )
		return DEFAULT;

	for( int n=0; n <= DEBUG; n++ )
	{
		const Level level = (Level)n;

		if( strcasecmp(str, LevelToStr(level)) == 0 )
			return level;
	}

	if( strcasecmp(str, "disable") == 0 || strcasecmp(str, "disabled") == 0 || strcasecmp(str, "none") == 0 )
		return SILENT;

	return DEFAULT;
}



	
