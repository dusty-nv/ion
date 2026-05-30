/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_IMAGE_IO_H__
#define __ION_IMAGE_IO_H__

#include <ion/config.h>


namespace ion
{

/**
 * Load a color image from disk into memory, in RGB/RGBA formats with pixel values 0-255.
 * Supported image file formats include: JPG, PNG, TGA, BMP, GIF, PSD, HDR, PIC, PNM
 *
 * @param path Path to the image file to load from disk.
 * @param width Reference to uint variable that gets set to the width of the image in pixels.
 *              If the width variable contains a non-zero value when it's passed in, the image is resized to this desired width.
 *              Otherwise if the value of width is 0, the image will be loaded with it's dimensions from the file on disk.
 * @param height Reference to uint variable that gets set to the height of the image in pixels.
 *               If the height variable contains a non-zero value when it's passed in, the image is resized to this desired height.
 *               Otherwise if the value of height is 0, the image will be loaded with it's dimensions from the file on disk.
 * @param channels Reference to uint variable that either selects RGB/RGBA format (3 for RGB or 4 for RGBA)
 *                 or gets set to the number of channels if neither of those values was specified.
 *
 * @returns Returns pointer to the image data, or NULL if an error occurred during loading.
 */
uint8_t* loadImage( string_view path, uint& width, uint& height, uint& channels );


/**
 * Save an image in RGB/BGR format to disk.
 * Supported image file formats include:  JPG, PNG, TGA, BMP
 *
 * @param path Desired filename of the saved image.
 * @param data Pointer to the buffer containing the image in system memory.
 * @param width Width of the image in pixels.
 * @param height Height of the image in pixels.
 * @param channels The number of channels (3 for RGB, 4 for RGBA)
 * @param quality Indicates the compression quality level (between 1 and 100) to be applied for JPEG and PNG images.
 *                A level of 1 correponds to reduced quality and maximum compression.
 *                A level of 100 corresponds to maximum quality and reduced compression.
 *                By default a level of 95 is used for high quality and moderate compression. 
 *                Note that this quality parameter only applies to JPEG and PNG, other formats will ignore it.
 *
 *  @returns True on success or false if an error occurred or the file could not be found.
 */
bool saveImage( string_view path, uint8_t* data, uint width, uint height, uint channels, uint quality=95 );


} // namespace ion

#endif

