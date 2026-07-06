/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_FILESYSTEM_H_
#define __ION_FILESYSTEM_H_

#include <ion/config.h>

namespace ion
{

///////////////////////////////////////////////////////////////////
/// @defgroup filesystem File I/O and path manipulation functions
///////////////////////////////////////////////////////////////////
///@{

/**
 * Given a relative path, resolve the absolute path using the working directory.
 *
 * For example, if the current working directory `/home/user/` and
 * `absolutePath("resources/example")` is called, then this function
 * would return the path `/home/user/resources/example`.
 * 
 * If the path is already an absolute path (i.e. it begins with `/` or `~/`)
 * then this function will be ignored and the path will be returned as-is.
 */
string abspath( string_view path );

/**
 * Return the filename from the path, including the file extension.
 * This returns the second component from `path_split()`
 */
string basename( string_view path );

/**
 * Return the directory of the specified path, removing the filename and extension.
 * This returns the first component from the `path_split()` function.
 * For example, `dirname("~/workspace/somefile.xml")` would return `"~/workspace/"`
 */
string dirname( string_view path );

/**
 * Return the current working directory of this process, or if `pid` is set
 * return the current working directory of the process with the given `pid`.
 */
string getcwd( pid_t pid=-1 );

/**
 * Return the directory of the executable running this process, or if `pid` is set
 * return the directory of the executable running the process with the given `pid`.
 */
string process_dir( pid_t pid=-1 );

/**
 * Return the path to the executable running this process, or if `pid` is set
 * return the path to the executable running the process with the given `pid`.
 */
string process_path( pid_t pid=-1 );

/**
 * Join two paths, and properly include a path separator (`/`) as needed.
 * For example, `path_join("~/workspace", "somefile.xml")` would return 
 * the string `"~/workspace/somefile.xml"`
 */
string path_join( string_view a, string_view b );

/**
 * Split a path into directory and filename components.
 * The directory will be returned first in the pair, and the filename second.
 *
 * For example, `path_split("~/workspace/subdir/file.txt")` would return
 * the pair `("~/workspace/subdir/", "file.txt")`
 */
std::pair<string, string> path_split( string_view path );

/**
 * Locate a file from common system locations and the current working directory.
 *
 * First, this function will check if the file exists at the path provided,
 * and if not it will check for the existance of the file in common system
 * locations such as "/opt", "/usr/local", and "/usr/local/bin".
 *
 * @return the confirmed path of the located file, or empty string if
 *         the file could not be found
 */
string locate_file( string_view path );

/**
 * Locate a file from a set of locations provided by the user, in addition 
 * to common system locations such as "/opt" and "/usr/local".
 *
 * @return the confirmed path of the located file, or empty string if
 *         the file could not be found
 */
string locate_file( string_view path, const vector<string>& locations );

/**
 * Loads a binary file into a buffer that it allocates.
 * @return the size in bytes read (or 0 on error)
 */
size_t load_file( string_view path, void** buffer );

/**
 * Read a text file into a string. It's assumed that the file is text, and that it is of a
 * managegable size (otherwise you should use buffering and read it line-by-line)
 *
 * @return the string containing the file contents, or an empty string if an error occurred.
 */
string read_file( string_view path );

/**
 * Return the path that a symbolic link redirects to. An empty string will be 
 * returned if an error occurred (for example, missing path or broken link)
 */
string read_link( string_view path );

/*
 * Reads a file and returns lines, optionally removing line breaks and 
 * leading/trailing whitespace (the default is to trim the lines)
 * Returns an empty vector if the file cannot be opened.
 */
vector<string> read_lines( string_view path, bool trimmed=true );

/**
 * File type masks that indicate if a filesystem entry is a regular file,
 * a directory, a symbolic link, a socket or system device, ect.
 */
enum FileTypes
{
	FILE_MISSING = 0,
	FILE_REGULAR = (1 << 0),
	FILE_DIR     = (1 << 1),
	FILE_LINK    = (1 << 2),
	FILE_CHAR    = (1 << 3),
	FILE_BLOCK   = (1 << 4),
	FILE_FIFO    = (1 << 5),
	FILE_SOCKET  = (1 << 6)
};

/**
 * Recursively create all the subdirectories needed to make the path valid, returning true on
 * on success or false if an error occurred.  By default it returns true if the directories 
 * already exist, unless `exist_ok=false`.  The default access permissions are `0700`.
 *
 * Here are some common permission modes in octal along with their corresponding flags:
 *
 *    - 0700 rwx------ (S_IRWXU)
 *    - 0777 rwxrwxrwx
 *    - 0644 rw-r--r--
 */
bool makedirs(string_view path, uint32_t mode=0700, bool exist_ok=true);

/**
 * Return a sorted list of the files in the specified directory.  listDir() will glob files from
 * the specified path, and filter against wildcard characters including `*` and `?`.
 * For example, valid paths would include `~/workspace`, `~/workspace/*.jpg`, ect.
 *
 * @see here for a description of wildcard matching:  https://www.man7.org/linux/man-pages/man7/glob.7.html
 *
 * @param path the path of the directory (may include wildcard characters)
 * @param[out] list the alphanumerically sorted output list of the files in the directory
 * @param mask filter by file type (by default, any file including directories will be included).
 *             The mask should consist of `FileTypes` OR'd together (e.g. `FILE_REGULAR|FILE_DIR`)
 */
bool list_dir( string_view path, vector<string>& list, uint32_t mask=0 );

/**
 * Overload of list_dir() that returns vector of globbed paths as opposed to filling a
 * pre-allocated vector by reference (see above for further documentation)
 */
inline vector<string> list_dir( string_view path, uint32_t mask=0 );

/**
 * Return true if the path exists and is a directory.  If `links=false` then paths that are
 * symbolic links will be rejected (symbolic links that aren't broken are included by default)
 */
bool dir_exists( string_view path, bool links=true );

/**
 * Verify path and return true if it exists, optionally filtering by type.
 * @param mask filter by file type (by default, any file including directories will be checked).
 *             The mask should consist of `FileTypes` OR'd together (e.g. `FILE_REGULAR|FILE_DIR`)
 */
bool file_exists( string_view path, uint32_t mask=0 );

/**
 * Return true if the file is one of the types in the `FileTypes` mask.
 * @param mask File types to check against (@see fileTypes)
 *             The mask should consist of fileTypes OR'd together (e.g. `FILE_REGULAR|FILE_DIR`)
 */
bool file_type( string_view path, uint32_t mask );

/**
 * Return the file type, or `FILE_MISSING` if it doesn't exist (@see FileTypes)
 */
uint32_t file_type( string_view path );

/**
 * Return the size (in bytes) of the specified file.
 * @param path The path of the file
 * @return If successful, the size of the file in bytes.
 *         On an error, -1 will be returned.
 */
ssize_t file_size( string_view path );

/**
 * Extract the file extension from the path.
 * This function will return all contents of the path to the right of the right-most `'.'`
 * The extension will be returned in all lowercase characters.
 */
string file_extension( string_view path );

/**
 * Return true if the file has the given extension, otherwise false.
 * For example, `file_ext("~/workspace/image.jpg", "jpg")` would return true.
 */
bool file_extension( string_view path, string_view extension );

/**
 * Return true if the file has one of the given extensions, otherwise false.
 */
bool file_extension( string_view path, const vector<string>& extensions );

/**
 * Return the input string with the file extension removed.
 * For example, `file_remove_ext("~/workspace/somefile.xml")`
 * would return `"~/user/somefile"`
 */
string file_remove_ext( string_view path );

/**
 * Return the input string with a changed file extension.
 * For example, `file_change_ext("~/workspace/somefile.xml", "zip")`
 * would return `~/user/somefile.zip`.
 */
string file_change_ext( string_view path, string_view extension );

///@}

// inline implementations
inline vector<string> list_dir( string_view path, uint32_t mask ) { 
	vector<string> ls; list_dir(path,ls,mask); return ls; 
}

} // namespace ion

#endif

