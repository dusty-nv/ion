/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
 
#include "ion/filesystem.h"
#include "ion/alphanum.h"
#include "ion/logging.h"
#include "ion/string.h"

#include <sys/stat.h>
#include <strings.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <glob.h>

#include <fstream>
#include <streambuf>
#include <algorithm>


namespace ion
{

// abspath
string abspath( string_view path )
{
	if( path.size() != 0 )
	{
		const char c = path[0];

		if( c == '/' || c == '\\' || c == '~' )
			return string(path);
	}

	return path_join(getcwd(), path);
}

// basename
string basename( string_view path )
{
	const string::size_type slashIdx = path.find_last_of("/");
	
	if( slashIdx == string::npos )
		return string(path);
	
	return string(path.substr(slashIdx + 1));
}

// dirname
string dirname( string_view path )
{
	const string::size_type slashIdx = path.find_last_of("/");

	if( slashIdx == string::npos || slashIdx == 0 )
		return string(path);

	return string(path.substr(0, slashIdx + 1));
}

// getcwd
string getcwd( pid_t pid )
{
	if( pid < 0 )
	{
		char buf[PATH_MAX];
		char* str = ::getcwd(buf, sizeof(buf));

		if( !str )
			return "";

		return string(buf);
	}
	else
	{
		return read_link("/proc/" + std::to_string(pid) + "/cwd");
	}
}

// process_dir
string process_dir( pid_t pid )
{
	return dirname(process_path(pid));
}

// process_path
string process_path( pid_t pid )
{
	return read_link(
		"/proc/" + (pid < 0 ? "self" : std::to_string(pid)) + "/exe"
	);
}

// path_join
string path_join( string_view a, string_view b )
{
	const size_t sa = a.size();
	const size_t sb = b.size();

	if( sa == 0 )
		return string(b);

	if( sb == 0 )
		return string(a);

	if( sa + sb >= PATH_MAX )
	{
		LogWarning("Overflow of PATH_MAX in path_join()\n\t- %s\n\t- %s", a.data(), b.data());
		return string("");
	}

	// copy first string into the buffer
	char str[PATH_MAX];
	strncpy(str, a.data(), sa);
	size_t cur = sa;

	// check if there is already a path separator at the end
	const char c = str[cur-1];

	if( c != '/' && c != '\\' )
		str[cur++] = '/';

	strncpy(str + cur, b.data(), sb);
	str[cur + sb] = '\0';
	
	return string(str);
}

// path_split
std::pair<string, string> path_split( string_view path )
{
	const string::size_type slashIdx = path.find_last_of("/");
	const string ext = file_extension(path);
	
	if( slashIdx == string::npos )
	{
		if( ext.length() > 0 )
			return std::pair<string, string>("", path);
		else
			return std::pair<string, string>(path, "");
	}
	
	return std::pair<string, string>(
		path.substr(0, slashIdx + 1), path.substr(slashIdx + 1)
	);
}

// locateFile
string locate_file( string_view path )
{
	return locate_file(path, {});
}

// locate_file
string locate_file( string_view path, const vector<string>& locations )
{
	// check the given path first
	if( file_exists(path) )
		return string(path);

	// check each location until the file is found
	const size_t numLocations = locations.size();

	for( size_t n=0; n < numLocations; n++ )
	{
		const string str = path_join(locations[n], path);

		if( file_exists(str) )
			return str;
	}

	// add standard search locations
	const vector<string> sys_locations = {
		std::move(process_dir()),
		"/usr/local/bin/",
		"/usr/local/",
		"/opt/"
	};

	// check system search locations
	const size_t numSysLocations = sys_locations.size();

	for( size_t n=0; n < numSysLocations; n++ )
	{
		const string str = path_join(sys_locations[n], path);

		if( file_exists(str) )
			return str;
	}

	return string("");
}

// load_file
size_t load_file( string_view path, void** buffer_out )
{
	// determine the file size
	const size_t size = file_size(path);

	if( size == 0 )
		return 0;
	
	// allocate memory to hold the file
	void* buffer = (void*)malloc(size);

	if( !buffer )
	{
		LogError("Failed to allocate %zu bytes to read %s", size, path.data());
		return 0;
	}

	// read the file
	FILE* file = fopen(path.data(), "rb");

	if( !file )
	{
		LogError("Failed to open %s", path.data());
		free(buffer);
		return 0;
	}

	// read the serialized engine into memory
	const ssize_t bytes_read = fread(buffer, 1, size, file);

	if( bytes_read != size )
	{
		LogError("Only read %zd of %zu bytes from %s", bytes_read, size, path.data());
		free(buffer);
		return 0;
	}

	fclose(file);

	if( buffer_out != NULL )
		*buffer_out = buffer;

	return bytes_read;
}

// read_file
string read_file( string_view path )
{
	// https://insanecoding.blogspot.com/2011/11/how-to-read-in-file-in-c.html
	std::ifstream in(path.data(), std::ios::in | std::ios::binary);

	if( !in )
	{
		LogError("Failed to find/open file %s", path.data());
		return string();
	}
	
	const string contents((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	
	if( contents.length() == 0 )
		LogWarning("File was empty (%s)", path.data());
	
	return contents;
}

// read_link
string read_link( string_view path )
{
	char buf[PATH_MAX];
	const ssize_t size = readlink(path.data(), buf, sizeof(buf));

	if( size <= 0 )
	{
		LogError("Failed to read link %s", path.data());
		return "";
	}
	
	buf[size] = '\0';  // readlink() does not NULL-terminate
	return string(buf);
}

// read_lines
vector<string> read_lines( string_view path, bool trimmed )
{
	string line;
	vector<string> lines;
    std::ifstream ifs(path.data());

    if( !ifs )
	{
		LogError("Failed to open file %s", path.data());
		return lines;
	}

    while( std::getline(ifs, line) ) 
	{
        if( trimmed )
			trim(line);

        lines.emplace_back(std::move(line));
    }

    return lines;
}

// makedirs
bool makedirs(string_view path, mode_t mode, bool exist_ok)
{
    string cur;
    cur.reserve(path.size());
	const vector<string> dirs = split(path, '/');

    for( auto dir : dirs )
    {
        cur += "/" + dir;

        if( mkdir(cur.c_str(), mode) == -1 ) 
        {
            if( !exist_ok || (exist_ok && errno != EEXIST) )
            {
                LogError("Failed to create directory %s (errno %i - %s)", cur.c_str(), errno, strerror(errno));
                return false;
            }
        }
    }

    return true;
}

// list_dir
bool list_dir( string_view path, vector<string>& output, uint32_t mask )
{
	glob_t glob_list;

	if( path.size() == 0 )
		return false;

	// add a wildcard under directories, otherwise just the dir will be returned
	const bool is_dir = file_type(path, FILE_DIR|FILE_LINK);

	// glob the files - https://www.man7.org/linux/man-pages/man3/glob.3.html
	const int result = glob(
		is_dir ? path_join(path, "*").c_str() : path.data(), 
		GLOB_PERIOD|GLOB_MARK|GLOB_BRACE|GLOB_TILDE_CHECK, 
		NULL, &glob_list
	);

	if( result != 0 )
	{
		if( result == GLOB_NOMATCH )
		{
			const char c = path[0];

			// if nothing was found and a full path wasn't specified, try the exe path
			if( c != '.' && c != '/' && c != '\\' && c != '*' && c != '?' && c != '~' )
				return list_dir(path_join(process_dir(), path), output, mask);
			else
				LogError("list_dir(%s) - found no matches", path.data());
		}
		else if( result == GLOB_NOSPACE )
		{
			LogError("list_dir(%s) - ran out of memory", path.data());
		}		
		else if( result == GLOB_ABORTED )
		{
			LogError("list_dir(%s) - aborted due to read error or permissions", path.data());
		}
		
		return false;
	}

	// populate the output vector, and filter by file type
	for( size_t n=0; n < glob_list.gl_pathc; n++ )
	{
		const string_view str = glob_list.gl_pathv[n];

		// filter references to self and parent dirs
		if( str.ends_with("./") || str.ends_with("../") )
			continue;

		// if there's a type mask, check that it matches
		if( mask != 0 && !file_type(str, mask) )
			continue; 

		output.emplace_back(str);
	}
		
	globfree(&glob_list);

	// sort list alphanumerically (glob actually already does this)
	std::sort(output.begin(), output.end(), doj::alphanum_less<string>());

	if( output.size() == 0 )
	{
		LogError("list_dir(%s) didn't match any files", path.data());
		return false;
	}

	return true;
}

// file_type
uint32_t file_type( string_view path )
{
	if( path.size() == 0 )
		return FILE_MISSING;

	struct stat fstat;
	const int result = stat(path.data(), &fstat);

	if( result == -1 )
		return FILE_MISSING;

	if( S_ISREG(fstat.st_mode) )
		return FILE_REGULAR;
	else if( S_ISDIR(fstat.st_mode) )
		return FILE_DIR;
	else if( S_ISLNK(fstat.st_mode) )
		return FILE_LINK;
	else if( S_ISCHR(fstat.st_mode) )
		return FILE_CHAR;
	else if( S_ISBLK(fstat.st_mode) )
		return FILE_BLOCK;
	else if( S_ISFIFO(fstat.st_mode) )
		return FILE_FIFO;
	else if( S_ISSOCK(fstat.st_mode) )
		return FILE_SOCKET;
	
	return FILE_MISSING;
}

// file_type
bool file_type( string_view path, uint32_t mask )
{
	if( path.size() == 0 )
		return false;

	const uint32_t type = file_type(path);
	
	if( type == FILE_MISSING )
		return false;
	
	if( mask == 0 )
		return true;
	
	if( (type & mask) != type )
		return false;
	
	return true;
}

// file_exists
bool file_exists( string_view path, uint32_t mask )
{
	return file_type(path, mask);
}

// file_size
ssize_t file_size( string_view path )
{
	if( path.size() == 0 )
		return -1;

	struct stat fstat;
	const int result = stat(path.data(), &fstat);

	if( result == -1 )
	{
		LogError("Could not read file size of %s (errno %i - %s)", path.data(), errno, strerror(errno));
		return -1;
	}
	else if( fstat.st_size == 0 )
	{
		LogWarning("Empty file:  %s", path.data());
		return 0;
	}

	return fstat.st_size;
}

// file_extension
string file_extension( string_view path )
{
	const string::size_type dotIdx = path.find_last_of(".");

	if( dotIdx == string::npos )
		return "";

	string ext = string(path.substr(dotIdx + 1));
	transform(ext.begin(), ext.end(), ext.begin(), tolower);
	return ext;
}

// file_extension
bool file_extension( string_view path, string_view extension )
{
	return file_extension(path, {path});
}

// file_extension
bool file_extension( string_view path, const vector<string>& extensions )
{
	const string pathExtension = file_extension(path);
	const size_t numExtensions = extensions.size();

	if( numExtensions == 0 || pathExtension.size() == 0 )
		return false;

	for( size_t n=0; n < numExtensions; n++ )
	{
		if( extensions[n].size() == 0 )
			continue;

		if( strcasecmp(pathExtension.c_str(), extensions[n].c_str()) == 0 )
			return true;
	}

	return false;
}

// file_remove_ext
string file_remove_ext( string_view path )
{
	const string::size_type dotIdx   = path.find_last_of(".");
	const string::size_type slashIdx = path.find_last_of("/");

    if( dotIdx == string::npos )
		return string(path);

	if( slashIdx != string::npos && dotIdx < slashIdx )
		return string(path);

    return string(path.substr(0, dotIdx));
}

// file_change_ext
string file_change_ext(string_view path, string_view extension)  
{
	return file_remove_ext(path).append(extension);
}

} // namespace ion