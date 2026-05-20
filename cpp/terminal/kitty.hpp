/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_TERMINAL_HPP_
#define __ION_KITTY_TERMINAL_HPP_

#include <ion/kitty.h>

#include <unistd.h>
#include <string.h>
#include <cstdarg>

#include <ion/logging.h>

namespace ion {

using namespace ion::kitty;


// Window dimensions
inline uint KittyTerminal::GetRows() const 	  { return rows; }
inline uint KittyTerminal::GetColumns() const { return cols; }
inline uint KittyTerminal::GetWidth() const   { return width; }
inline uint KittyTerminal::GetHeight() const  { return height; }


// AddEventHandler
template<typename F> 
void KittyTerminal::AddEventHandler(F&& f)
{
	eventHandlers.emplace_back(std::forward<F>(f));
}

// SetColors
inline bool KittyTerminal::SetColors(uint8_t fg, uint8_t bg)
{
	const bool has_fg = (fg != COLOR_DEFAULT);
	const bool has_bg = (bg != COLOR_DEFAULT);

	if( !has_fg && !has_bg )
		return false;

	// adjust color indexing
	bg += 10;

	if( has_fg && has_bg )
		print("\x1B[0;%hhu;%hhum", fg, bg);
	else if( has_fg )
		print("\x1B[0;%hhum", fg);
	else if( has_bg )
		print("\x1B[0;%hhum", bg);

	return true;
}


// ResetColors
inline void KittyTerminal::ResetColors()
{
	put("\x1B[0m");
}


// DrawRect
inline void KittyTerminal::DrawRect(int x, int y, int width, int height,
									uint8_t fg, uint8_t bg, uint8_t s)
{
	const wchar_t styles[][8] = {
		{ L'┏', L'━', L'┓', L'┃', L'┛', L'━', L'┗', L'┃' },
		{ L'┌', L'─', L'┐', L'│', L'┘', L'─', L'└', L'│' },
		{ L'▛', L'▀', L'▜', L'▐', L'▟', L'▄', L'▙', L'▌' },
		{ L'╭', L'─', L'╮', L'│', L'┘', L'─', L'╰', L'│' },
	};

	bool colors = SetColors(fg, bg);

	// header
	print("\x1B[%i;%iH%lc", y, x, styles[s][0]);
	put(styles[s][1], width - 2);
	put(styles[s][2]);

	// rows
	for( int r=1; r < height-1; r++ )
	{
		print("\x1B[%i;%iH%lc", y + r, x, styles[s][7]);
		put(' ', width - 2);
		put(styles[s][3]);
	}

	// footer
	print("\x1B[%i;%iH%lc", y + height - 1, x, styles[s][6]);
	put(styles[s][5], width - 2);
	put(styles[s][4]);
	
	if( colors )
		ResetColors();
}


// Put
inline uint KittyTerminal::put(char c, uint repeat)
{
	if( outputLen + repeat >= sizeof(outputBuffer) )
		Flush();

	for( uint n=0; n < repeat; n++ )
		outputBuffer[outputLen++] = c;

	return repeat;
}

// Put
inline uint KittyTerminal::put(wchar_t c, uint repeat)
{
	char* output = outputBuffer + outputLen;
	const uint size = wcrtomb(output, c, NULL);
	const uint tlen = size * repeat;

	if( outputLen + tlen >= sizeof(outputBuffer) )
		Flush();

	for( uint n=1; n < repeat; n++ ) {
		output += size;
		memcpy(output, output-size, size);
	}

	outputLen += tlen;
	return repeat;
}

// Put
inline uint KittyTerminal::put(const char* str, size_t len)
{
	if( !str )
		return 0;

	if( !len ) {
		len = strlen(str);
		if( !len ) return 0;
	}

	if( outputLen + len >= sizeof(outputBuffer) )
		Flush();

	memcpy(outputBuffer + outputLen, str, len);
	outputLen += len;
	return len;
}

// Print
inline uint KittyTerminal::print(const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);

	while(true)
	{
		const int res = vsnprintf(
			outputBuffer + outputLen, 
			sizeof(outputBuffer) - outputLen, 
			fmt, args
		);

		if( res <= 0 )
			return 0;

		if( outputLen + res < sizeof(outputBuffer) ) {
			outputLen += res;
			return res;
		}
		else {
			Flush(); // partial write
			continue;
		}
	}
}

// Flush
inline void KittyTerminal::Flush()
{
	if( !outputLen )
		return;

	::write(STDOUT_FILENO, outputBuffer, outputLen);
	const uint res = outputLen;
	outputLen = 0;
}

// Write
inline void KittyTerminal::Write(const char* str, size_t len)
{
	if( len == 0 )
		len = strlen(str);

	::write(STDOUT_FILENO, str, len);
	//puts(str);
	//fflush(stdout);
}

// Flush
/*inline void KittyTerminal::Flush(const char* str) 
{
    if( str != NULL ) {
        while(true) {
            const char c = *str;
            if(c == '\n')      return;
            else if(c == '\0') break;
            ++str;
        }
    }

    fflush(stdout);
}*/

// Clear
inline void KittyTerminal::Clear() 
{
	Write("\x1B[2J");
}

// ShowCursor
inline void KittyTerminal::ShowCursor(bool visible)
{
	if( visible )
		Write("\x1B[?25h");
	else
		Write("\x1B[?25l");
}

// SetPosition
inline void KittyTerminal::SetPosition(int x, int y)
{
	printf("\x1B[%d;%dH", y, x);
    fflush(stdout);
}

// SetAlternateMode (other code: ?47h / ?47l)
inline void KittyTerminal::SetAlternateMode(bool enabled)
{
	if( enabled )
		Write("\x1B[?1049h");
	else
		Write("\x1B[?1049l"); 
}


//-----------------------------------------------------------------------------
// Events
//-----------------------------------------------------------------------------
inline KittyEvent::KittyEvent(uint8_t type, uint8_t keycode, uint8_t mods) : 
	type(type), keycode(keycode), mods(mods) {}

inline KittyEvent::KittyEvent(uint8_t type, uint8_t button, uint16_t x, uint16_t y) : 
	type(type), button(button), x(x), y(y) {}
    
inline bool KittyEvent::KittyEvent::alt() const {
    return key() && mods & KEY_ALT;
}

inline bool KittyEvent::KittyEvent::ctrl() const {
    return key() && mods & KEY_CTRL;
}

inline bool KittyEvent::shift() const {
    return key() && mods & KEY_SHIFT;
}

inline bool KittyEvent::key() const {
    return type == KITTY_KEY;
}

inline bool KittyEvent::key(uint8_t key) const {
    if( !this->key() )
        return false;

    if( keycode == key )
        return true;

    if( key >= 65 && key <= 90 && key + 32 == keycode )
        return true;

    if( key >= 97 && key <= 122 && key - 32 == keycode )
        return true;

    return false;
}

inline bool KittyEvent::mouse() const {
    return type >= KITTY_MOUSE_MOVE && type <= KITTY_WHEEL_RIGHT;
}

inline void KittyEvent::print(const char* end, bool flush) const 
{
    if( key() ) {
        if( mods != 0 )
            printf("%-11s  key=%s (%hhu)  mods=%s (0x%hhX)%s", type_str(), key_str(), keycode, mod_str(), mods, end);
        else
            printf("%-11s  key=%s (%hhu)%s", type_str(), key_str(), keycode, end);
    }
    else if( mouse() )
        printf("%-11s  btn=%hhu x=%hu y=%hu%s", type_str(), button, x, y, end);
    else
        printf("%-11s  type=%hhu%s", type_str(), type, end);

    if( flush )
        fflush(stdout);
}

//-----------------------------------------------------------------------------
// Event code lookups
//-----------------------------------------------------------------------------
constexpr const char* KITTY_EVENT_TYPES[] = {
    "UNKNOWN",
    "KEY_PRESS",
    "MOUSE_MOVE",
    "MOUSE_DOWN",
    "MOUSE_UP",
    "WHEEL_UP",
    "WHEEL_DOWN",
    "WHEEL_LEFT",
    "WHEEL_RIGHT"
};

constexpr const char* KITTY_KEY_CODES[] = {
    "NULL",
    "Home", "Insert", "Delete", "End",
    "Page Up", "Page Down",
    "Up", "Down", "Left", "Right",
    "F1", "F2", "F3", "F4", "F5", "<16>",
    "F6", "F7", "F8", "F9", "F10", "<22>",
    "F11", "F12", "<25>", "<26>",
    "Escape", "Enter", "Tab", "Backspace", "<31>",
    " ", "!", "'", "#", "$", "%", "&", "\"", 
    "(", ")", "*", "+", ",", "-", ".", "/", 
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", 
    ":", ";", "<", "=", ">", "?", "@", 
    "A", "B", "C", "D", "E", "F", "G", "H", "I", 
    "J", "K", "L", "M", "N", "O", "P", "Q", "R", 
    "S", "T", "U", "V", "W", "X", "Y", "Z", 
    "[", "\\", "]", "^", "_", "`", 
    "a", "b", "c", "d", "e", "f", "g", "h", "i", 
    "j", "k", "l", "m", "n", "o", "p", "q", "r", 
    "s", "t", "u", "v", "w", "x", "y", "z", 
    "{", "|", "}", "~", "Delete"
};

inline const char* KittyEvent::type_str() const {
    return type_str(type);
}

inline const char* KittyEvent::type_str(uint8_t type) 
{
    return KITTY_EVENT_TYPES[type];
}

inline const char* KittyEvent::key_str() const {
    return key_str(keycode);
}

inline const char* KittyEvent::key_str(uint8_t key) 
{
    return key > 127 ? KITTY_KEY_CODES[0] : KITTY_KEY_CODES[key];
}

inline const char* KittyEvent::mod_str() const {
    return mod_str(mods);
}

inline const char* KittyEvent::mod_str(uint8_t mods) 
{
    const bool s = mods & KEY_SHIFT;
    const bool a = mods & KEY_ALT;
    const bool c = mods & KEY_CTRL;
    const bool n = mods & KEY_NUMLOCK;
    const bool l = mods & KEY_CAPSLOCK;

    if(s) {
        if(c) {
            if(a)  return "Shift+Ctrl+Alt";
            else   return "Shift+Ctrl";
        }
        else if(a) return "Shift+Alt";
        else       return "Shift";
    }
    else if(c) {
        if(a)  return "Ctrl+Alt";
        else   return "Ctrl";
    }
    else if(a) return "Alt";
    else if(l) return "CapsLock";
    else if(n) return "NumLock";
    else       return "";
}

} // namespace ion

#endif

