/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_LOGGING_H_
#define __ION_LOGGING_H_

#include <ion/datetime.h>


namespace ion
{

/**
 * Defines the logging level of a message, and the threshold
 * used by the logger to either drop or output messages.
 * @ingroup log
 */
enum LogLevel
{
	LOG_SILENT=0,        /**< No messages are output. */
	LOG_ERROR,           /**< Major errors that may impact application execution. */
	LOG_WARNING,         /**< Warning conditions where the application may be able to proceed in some capacity. */
	LOG_SUCCESS,         /**< Successful events (e.g. the loading or creation of a resource) */
	LOG_INFO,            /**< Informational messages that are more important than VERBOSE messages */
	LOG_VERBOSE,         /**< Verbose details about program execution */
	LOG_DEBUG,           /**< Low-level debugging (disabled by default) */
	LOG_DEFAULT=LOG_INFO /**< The default level is `INFO` */
};

/**
 * Message logging with a variable level of output and destinations.
 * @ingroup log
 */
class Log
{
public:
	/**
	 * Get the current logging level.
	 */
	static inline LogLevel GetLevel()			    { return mLevel; }

	/**
	 * Set the current logging level.
	 */
	static inline void SetLevel( LogLevel level )   { mLevel = level; }
    
	/**
	 * Check if this log level is active.
	 */
	static inline bool AtLevel(LogLevel level)		{ return level <= mLevel; }

	/**
	 * Get the current log output.
	 */
	static inline FILE* GetFile()				    { return mFile; }

	/**
	 * Get the filename of the log output.
	 * This may also return `"stdout"` or `"stderror"`.
	 */
	static inline const char* GetFilename()		    { return mFilename.c_str(); }

	/**
	 * Set the logging output.
	 * This can be a built-in file, like `stdout` or `stderr`,
	 * or a file that has been opened by the user.
	 */
	static void SetFile( FILE* file );

	/**
	 * Set the logging output.
	 * Can be `"stdout"`, `"stderr"`, `"log.txt"`, ect.
	 */
	static void SetFile( const char* filename );

	/**
	 * Convert a logging level to string.
	 */
	static const char* LevelToStr( LogLevel level );

	/**
	 * Parse a logging level from a string. 
	 */
	static LogLevel LevelFromStr( const char* str );

	/**
	 * Return a list of the log levels.
	 */
	static std::vector<std::string> GetLevels();

protected:
	static LogLevel mLevel;
	static FILE*    mFile;
	static string   mFilename;
};


/**
 * Log a printf-style error message (Log::ERROR)
 * @ingroup log
 */
#define LogError(format, args...)     LogMessageLevel(ion::LOG_ERROR, LOG_COLOR_RED LOG_LEVEL_PREFIX_ERROR format LOG_COLOR_RESET, ## args)

/**
 * Log a printf-style warning message (Log::WARNING)
 * @ingroup log
 */
#define LogWarning(format, args...)	  LogMessageLevel(ion::LOG_WARNING, LOG_COLOR_YELLOW LOG_LEVEL_PREFIX_WARNING format LOG_COLOR_RESET, ## args)

/**
 * Log a printf-style success message (Log::SUCCESS)
 * @ingroup log
 */
#define LogSuccess(format, args...)	  LogMessageLevel(ion::LOG_SUCCESS, LOG_COLOR_GREEN LOG_LEVEL_PREFIX_SUCCESS format LOG_COLOR_RESET, ## args)

/**
 * Log a printf-style info message (Log::INFO)
 * @ingroup log
 */
#define LogInfo(format, args...)      LogMessageLevel(ion::LOG_INFO, LOG_LEVEL_PREFIX_INFO format, ## args)

/**
 * Log a printf-style verbose message (Log::VERBOSE)
 * @ingroup log
 */
#define LogVerbose(format, args...)   LogMessageLevel(ion::LOG_VERBOSE, LOG_COLOR_DIM LOG_LEVEL_PREFIX_VERBOSE format LOG_COLOR_RESET, ## args)

/**
 * Log a printf-style debug message (Log::DEBUG)
 * @ingroup log
 */
#define LogDebug(format, args...)     LogMessageLevel(ion::LOG_DEBUG, LOG_COLOR_DIM LOG_LEVEL_PREFIX_DEBUG format LOG_COLOR_RESET, ## args)



///////////////////////////////////////////////////////////////////
/// @name Logging Internals
/// @internal
/// @ingroup log
///////////////////////////////////////////////////////////////////

///@{

#ifdef LOG_DISABLE_TIMESTAMP
	#define LogMessageLevel(level, format, args...) { \
		if( level <= ion::Log::GetLevel() ) \
			fprintf(ion::Log::GetFile(), format LOG_NEWLINE, ## args); \
			if( ion::Log::GetFile() != stdout ) \
				fflush(ion::Log::GetFile()); \
		}
#else
	#define LogMessageLevel(level, format, args...) \
		if( level <= ion::Log::GetLevel() ) { \
			fprintf(ion::Log::GetFile(), \
				LOG_COLOR_DARK_GRAY "[%s]" LOG_COLOR_RESET format LOG_NEWLINE, \
				ion::timefmt().c_str(), ## args); \
			if( ion::Log::GetFile() != stdout ) \
				fflush(ion::Log::GetFile()); \
		}
#endif

#ifdef LOG_DISABLE_NEWLINE
	#define LOG_NEWLINE ""
#else
	#define LOG_NEWLINE "\n"
#endif

#ifdef LOG_DISABLE_COLORS
	#define LOG_COLOR_RESET      ""
	#define LOG_COLOR_RED        ""
	#define LOG_COLOR_GREEN      ""
	#define LOG_COLOR_YELLOW     ""
	#define LOG_COLOR_BLUE       ""
	#define LOG_COLOR_MAGENTA    ""
	#define LOG_COLOR_CYAN       ""
	#define LOG_COLOR_LIGHT_GRAY ""
	#define LOG_COLOR_DARK_GRAY  ""
#else
	// https://misc.flogisoft.com/bash/tip_colors_and_formatting
	#define LOG_COLOR_RESET      "\033[0m"
	#define LOG_COLOR_RED        "\033[0;31m"
	#define LOG_COLOR_GREEN      "\033[0;32m"
	#define LOG_COLOR_YELLOW     "\033[0;33m"
	#define LOG_COLOR_BLUE       "\033[0;34m"
	#define LOG_COLOR_MAGENTA    "\033[0;35m"
	#define LOG_COLOR_CYAN       "\033[0;36m"
	#define LOG_COLOR_LIGHT_GRAY "\033[0;37m"
	#define LOG_COLOR_DARK_GRAY  "\033[0;90m"
	#define LOG_COLOR_DIM		 "\033[0;2m"
#endif

#ifdef LOG_DISABLE_LEVEL_PREFIX
	#define LOG_LEVEL_PREFIX_ERROR    ""
	#define LOG_LEVEL_PREFIX_WARNING  ""
	#define LOG_LEVEL_PREFIX_SUCCESS  ""
	#define LOG_LEVEL_PREFIX_INFO     ""
	#define LOG_LEVEL_PREFIX_VERBOSE  ""
	#define LOG_LEVEL_PREFIX_DEBUG    ""
#else
	#define LOG_LEVEL_PREFIX_ERROR	 "[E] "
	#define LOG_LEVEL_PREFIX_WARNING "[W] "
	#define LOG_LEVEL_PREFIX_SUCCESS "[S] "
	#define LOG_LEVEL_PREFIX_INFO    "[I] "
	#define LOG_LEVEL_PREFIX_VERBOSE "[V] "
	#define LOG_LEVEL_PREFIX_DEBUG   "[D] "
#endif

///@}

} // namespace ion

#endif

