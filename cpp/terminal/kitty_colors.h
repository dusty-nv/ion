/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_STYLE_H_
#define __ION_KITTY_STYLE_H_

#include <ion/kitty.h>


namespace ion::kitty
{

//-----------------------------------------------------------------------------
// Color / style escape sequences
//-----------------------------------------------------------------------------
#define STYLE_ESC(x)   STYLE_STR(x) 
#define STYLE_STR(x)   "\x1B[" #x "m"
#define STRINGIFY(x)   #x

#define STYLE_RESET    STYLE_ESC(0)
#define COLOR_RESET    STYLE_ESC(39;49)

#define BOLD_ON        STYLE_ESC(1)
#define DIM_ON         STYLE_ESC(2)
#define ITALICS_ON     STYLE_ESC(3)
#define UNDERLINE_ON   STYLE_ESC(4)
#define BLINK_ON       STYLE_ESC(5)
#define REVERSE_ON     STYLE_ESC(7)
#define HIDDEN_ON      STYLE_ESC(8)

#define BOLD_OFF       STYLE_ESC(22)
#define DIM_OFF        STYLE_ESC(22)
#define ITALICS_OFF    STYLE_ESC(23)
#define UNDERLINE_OFF  STYLE_ESC(24)
#define BLINK_OFF      STYLE_ESC(25)
#define REVERSE_OFF    STYLE_ESC(27)
#define HIDDEN_OFF     STYLE_ESC(28)

#define BOLD(str)      BOLD_ON str BOLD_OFF
#define DIM(str)       DIM_ON str DIM_OFF
#define ITALICS(str)   ITALICS_ON str ITALICS_OFF
#define UNDERLINE(str) UNDERLINE_ON str UNDERLINE_OFF
#define BLINK(str)     BLINK_ON str BLINK_OFF
#define REVERSE(str)   REVERSE_ON str REVERSE_OFF
#define HIDDEN(str)    HIDDEN_ON str HIDDEN_OFF

#define FG(color)      STYLE_ESC(COLOR_FG_ ## color)
#define BG(color)      STYLE_ESC(COLOR_BG_ ## color)

#define FG_RGB(r,g,b)  "\x1b[38;2;" STRINGIFY(r) ";" STRINGIFY(g) ";" STRINGIFY(b) "m"
#define BG_RGB(r,g,b)  "\x1b[48;2;" STRINGIFY(r) ";" STRINGIFY(g) ";" STRINGIFY(b) "m"

#define COLOR(fg, str)       FG(color) str FG(DEFAULT)
#define COLORS(fg, bg, str)  FG(color) BG(color) str COLOR_RESET
#define COLOR_BG(bg, str)    BG(color) str BG(DEFAULT)
#define COLOR_RGB(str,r,g,b) FG_RGB(r,g,b) str FG(DEFAULT)


//-----------------------------------------------------------------------------
// Color codes
//-----------------------------------------------------------------------------
#define COLOR_FG_DEFAULT 39
#define COLOR_FG_RED 31
#define COLOR_FG_GREEN 32
#define COLOR_FG_YELLOW 33
#define COLOR_FG_BLUE 34
#define COLOR_FG_MAGENTA 35
#define COLOR_FG_CYAN 36
#define COLOR_FG_LIGHT_GRAY 37
#define COLOR_FG_DARK_GRAY 90
#define COLOR_FG_LIGHT_RED 91
#define COLOR_FG_LIGHT_GREEN 92
#define COLOR_FG_LIGHT_YELLOW 93
#define COLOR_FG_LIGHT_BLUE 94
#define COLOR_FG_LIGHT_MAGENTA 95
#define COLOR_FG_LIGHT_CYAN 96
#define COLOR_FG_WHITE 97

#define COLOR_BG_DEFAULT 49
#define COLOR_BG_RED 41
#define COLOR_BG_GREEN 42
#define COLOR_BG_YELLOW 43
#define COLOR_BG_BLUE 44
#define COLOR_BG_MAGENTA 45
#define COLOR_BG_CYAN 46
#define COLOR_BG_LIGHT_GRAY 47
#define COLOR_BG_DARK_GRAY 100
#define COLOR_BG_LIGHT_RED 101
#define COLOR_BG_LIGHT_GREEN 102
#define COLOR_BG_LIGHT_YELLOW 103
#define COLOR_BG_LIGHT_BLUE 104
#define COLOR_BG_LIGHT_MAGENTA 105
#define COLOR_BG_LIGHT_CYAN 106
#define COLOR_BG_WHITE 107


//-----------------------------------------------------------------------------
// Box & line characters
//-----------------------------------------------------------------------------
#define BOX_TOP             BOX_HORIZONTAL_LT
#define BOX_BOTTOM          BOX_HORIZONTAL_LT
#define BOX_HORIZONTAL      BOX_HORIZONTAL_LT

#define BOX_LEFT            BOX_VERTICAL_LT
#define BOX_RIGHT           BOX_VERTICAL_LT
#define BOX_VERTICAL        BOX_VERTICAL_LT

#define BOX_TOP_LEFT        BOX_TOP_LEFT_LT
#define BOX_TOP_RIGHT       BOX_TOP_RIGHT_LT
#define BOX_BOTTOM_RIGHT    BOX_BOTTOM_RIGHT_LT
#define BOX_BOTTOM_LEFT     BOX_BOTTOM_LEFT_LT

#define BOX_TEE             BOX_TEE_LT 
#define BOX_TEE_UP          BOX_TEE_UP_LT 
#define BOX_TEE_DOWN        BOX_TEE_DOWN_LT
#define BOX_TEE_LEFT        BOX_TEE_LEFT_LT
#define BOX_TEE_RIGHT       BOX_TEE_RIGHT_LT

#define BOX_VERTICAL_LT     "\xe2\x94\x82"  // │
#define BOX_HORIZONTAL_LT   "\xe2\x94\x80"  // ─
#define BOX_TOP_LEFT_LT     "\xe2\x94\x8c"  // ┌
#define BOX_TOP_RIGHT_LT    "\xe2\x94\x90"  // ┐
#define BOX_BOTTOM_RIGHT_LT "\xe2\x94\x98"  // ┘
#define BOX_BOTTOM_LEFT_LT  "\xe2\x94\x94"  // └

#define BOX_VERTICAL_MD     "\xe2\x94\x83"  // ┃
#define BOX_HORIZONTAL_MD   "\xe2\x94\x81"  // ━
#define BOX_TOP_LEFT_MD     "\xe2\x94\x8f"  // ┏
#define BOX_TOP_RIGHT_MD    "\xe2\x94\x93"  // ┓
#define BOX_BOTTOM_RIGHT_MD "\xe2\x94\x9b"  // ┛
#define BOX_BOTTOM_LEFT_MD  "\xe2\x94\x97"  // ┗

#define BOX_TEE_LT          "\xe2\x94\xbc"  // ┼
#define BOX_TEE_UP_LT       "\xe2\x94\xb4"  // ┴
#define BOX_TEE_DOWN_LT     "\xe2\x94\xac"  // ┬
#define BOX_TEE_LEFT_LT     "\xe2\x94\x9c"  // ├
#define BOX_TEE_RIGHT_LT    "\xe2\x94\xa4"  // ┤

#define BOX_TEE_MD          "\xe2\x95\x8b"  // ╋
#define BOX_TEE_UP_MD       "\xe2\x94\xbb"  // ┻
#define BOX_TEE_DOWN_MD     "\xe2\x94\xb3"  // ┳
#define BOX_TEE_LEFT_MD     "\xe2\x94\xa3"  // ┣
#define BOX_TEE_RIGHT_MD    "\xe2\x94\xab"  // ┫

#define BOX_STRLEN 3 


//-----------------------------------------------------------------------------
// Box drawing functions
//-----------------------------------------------------------------------------
#define KITTY_TOP    (1 << 1)  // draw top segment
#define KITTY_BOTTOM (1 << 2)  // draw bottom segment
#define KITTY_BORDER (1 << 3)  // draw all sides
#define KITTY_BOLD   (1 << 4)  // use heavy font
#define KITTY_LINE   (1 << 5)  // horizontal divider
#define KITTY_MID    (1 << 6)  // dual-column midpoints
#define KITTY_ROW    (1 << 7)  // empty row with sides

/**< Draw box shapes and outlines to terminal stream */
inline void kitty_box(KittyElement* io, int x, int y, int width, int height, uint32_t flags)
{
    if( flags & KITTY_BORDER ) {
        flags &= KITTY_BORDER;
        kitty_box(io, x, y++, width, height, flags | KITTY_TOP);

        for( int r=0; r < height; r++ )
            kitty_box(io, x, y++, width, height, flags | KITTY_ROW);

        kitty_box(io, x, y++, width, height, flags | KITTY_BOTTOM);
    }

    io->move(x,y);

    if( flags & KITTY_MID ) {
        const int mid = (width - 3) / 2;

        if( flags & KITTY_TOP ) {
            io->puts(BOX_TOP_LEFT, BOX_STRLEN);
            io->puts(BOX_TOP, BOX_STRLEN, mid);
            io->puts(BOX_TEE_DOWN, BOX_STRLEN);
            io->puts(BOX_TOP, BOX_STRLEN, mid);
            io->puts(BOX_TOP_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_BOTTOM ) {
            io->puts(BOX_BOTTOM_LEFT, BOX_STRLEN);
            io->puts(BOX_BOTTOM, BOX_STRLEN, mid);
            io->puts(BOX_TEE_UP, BOX_STRLEN);
            io->puts(BOX_BOTTOM, BOX_STRLEN, mid);
            io->puts(BOX_BOTTOM_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_LINE ) {
            io->puts(BOX_TEE_LEFT, BOX_STRLEN);
            io->puts(BOX_HORIZONTAL, BOX_STRLEN, mid);
            io->puts(BOX_TEE, BOX_STRLEN);
            io->puts(BOX_HORIZONTAL, BOX_STRLEN, mid);
            io->puts(BOX_TEE_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_ROW ) {
            io->puts(BOX_LEFT, BOX_STRLEN);
            io->put(' ', mid);
            io->puts(BOX_TEE, BOX_STRLEN);
            io->put(' ', mid);
            io->puts(BOX_RIGHT, BOX_STRLEN);
        }
    }
    else {
        if( flags & KITTY_TOP ) {
            io->puts(BOX_TOP_LEFT, BOX_STRLEN);
            io->puts(BOX_TOP, BOX_STRLEN, width-2);
            io->puts(BOX_TOP_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_BOTTOM ) {
            io->puts(BOX_BOTTOM_LEFT, BOX_STRLEN);
            io->puts(BOX_BOTTOM, BOX_STRLEN, width-2);
            io->puts(BOX_BOTTOM_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_LINE ) {
            io->puts(BOX_TEE_LEFT, BOX_STRLEN);
            io->puts(BOX_HORIZONTAL, BOX_STRLEN, width-2);
            io->puts(BOX_TEE_RIGHT, BOX_STRLEN);
        }
        else if( flags & KITTY_ROW ) {
            io->puts(BOX_LEFT, BOX_STRLEN);
            io->put(' ', width-2);
            io->puts(BOX_RIGHT, BOX_STRLEN);
        }
    }
    
}

/**< Draw box shapes (components not needing the height) */
inline void kitty_box(KittyElement* io, int x, int y, int width, uint32_t flags) {
    kitty_box(io, x, y, width, 0, flags);
}

} // namespace ion

#endif

