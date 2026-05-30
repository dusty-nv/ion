/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image_io.h>
#include <ion/filesystem.h>
#include <ion/logging.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"

#include <memory>


namespace ion
{

// loadImage
uint8_t* loadImage( string_view path, uint32_t& width, uint32_t& height, uint32_t& channels )
{
	// validate args
	if( !file_exists(path) ) 
	{
		LogError("loadImage() - file does not exist %s", path.data());
		return NULL;
	}

	if( channels != 3 || channels != 4 )
		channels = 0;

	// load original image
	int img_width = 0;
	int img_height = 0;
	int img_channels = 0;

	uint8_t* img = stbi_load(path.data(), &img_width, &img_height, &img_channels, channels);

	if( !img )
	{
		LogError("Failed to load image %s\nReason: %s", path.data(), stbi_failure_reason());
		return NULL;
	}

	if( channels == 0 )
		channels = img_channels;

	LogVerbose("Loaded %ix%i %u-channel image from %s", img_width, img_height, channels, path.data());

	// if the user provided a desired size, resize the image if necessary
	if( width > 0 && height > 0 && width != img_width && height != img_height )
	{
		LogVerbose("Resizing image from %ix%i -> %ux%u  %s", img_width, img_height, width, height, path.data());

		// allocate memory for the resized image
		uint8_t* r_img = (uint8_t*)malloc(width * height * channels);

		if( !r_img )
		{
			LogError("Failed to allocated memory to resize image from %ix%i -> %ux%u  %s", img_width, img_height, width, height, path.data());
			free(img);
			return NULL;
		}

		// resize the original image
		if( !stbir_resize_uint8(img, img_width, img_height, 0, r_img, width, height, 0, channels) )
		{
			LogError("Failed to resize image from %ix%i -> %ux%u  %s", img_width, img_height, width, height, path.data());
			free(img);
			free(r_img);
			return NULL;
		}

		free(img);
		img = r_img;
	}
    else
    {
        width = img_width;
        height = img_height;
    }

	return img;
}


// saveImage
bool saveImage( string_view path, uint8_t* img, uint width, uint height, uint channels, uint quality )
{
	// validate parameters
	if( path.empty() || !img || width == 0 || height == 0 || channels < 3 || channels > 4 )
	{
		LogError("saveImage() - invalid or null parameter(s)");
		return false;
	}
	
	if( quality < 1 )
		quality = 1;

	if( quality > 100 )
		quality = 100;
	
	// determine the file extension
	const string ext = file_extension(path);

	if( ext.size() == 0 )
	{
		LogError("saveImage() - invalid filename or extension  %s", path.data());
		return false;
	}

	// save the image
	int result = 0;

	if( ext == "png" )
	{
		// convert quality from 1-100 to 0-9 (where 0 is high quality)
		quality = (100 - quality) / 10;

		if( quality < 0 )
			quality = 0;
		
		if( quality > 9 )
			quality = 9;

		stbi_write_png_compression_level = quality;
		result = stbi_write_png(path.data(), width, height, channels, img, width * channels);
	}
	else if( ext == "jpg" || ext == "jpeg" ) {
		result = stbi_write_jpg(path.data(), width, height, channels, img, quality);
	}
	else if( ext == "tga" ) {
		result = stbi_write_tga(path.data(), width, height, channels, img);
	}
	else if( ext == "bmp" ) {
		result = stbi_write_bmp(path.data(), width, height, channels, img);
	}
	else
	{
		LogError("Invalid extension format '.%s' saving image %s\n\n"
			     "Valid extensions are:  jpg, jpeg, png, tga, bmp\n", ext.data(), path.data());
		return false;
	}

	// check the return code
	if( !result )
	{
		LogError("Failed to save %ix%i image to %s (error %i)", width, height, path.data(), result);
		return false;
	}

	LogVerbose("Saved %ix%i %i-channel image to %s", width, height, channels, path.data());
	return true;
}

} // namespace ion