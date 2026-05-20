/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_STYLE_H_
#define __ION_KITTY_STYLE_H_

#include <ion/kitty.h>


// Forward declarations
struct termios;


namespace ion::kitty
{

/** 
 * Drawing styles (TODO bitfield)
 */
enum KittyStyle
{
	STYLE_DEFAULT = 0,
	STYLE_LIGHT,
	STYLE_HEAVY,
	STYLE_ROUND
};

/**
 * Foreground/background colors
 */
enum KittyColor
{
	COLOR_DEFAULT = 39,
	BLACK = 30,
	RED,
	GREEN,
	YELLOW,
	BLUE,
	MAGENTA,
	CYAN,
	LIGHT_GRAY,
	DARK_GRAY = 90,
	LIGHT_RED,
	LIGHT_GREEN,
	LIGHT_YELLOW,
	LIGHT_BLUE,
	LIGHT_MAGENTA,
	LIGHT_CYAN,
	WHITE
};

} // namespace ion

#endif

