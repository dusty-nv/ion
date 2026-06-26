/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_TERMINAL_HPP_
#define __ION_KITTY_TERMINAL_HPP_

#include <ion/kitty.h>
#include <ion/kitty_element.hpp>


namespace ion::kitty 
{

// Window dimensions
inline int KittyTerminal::rows() const    { return cells.y; }
inline int KittyTerminal::columns() const { return cells.x; }
inline int KittyTerminal::width() const   { return pixels.x; }
inline int KittyTerminal::height() const  { return pixels.y; }

// cell -> pixels
inline int2 KittyTerminal::px(int cx, int cy) const {
    return int2(cx * dpi.x, cy * dpi.y);
}

// pixels -> cell
inline int2 KittyTerminal::cell(int px, int py) const {
    return int2(px / dpi.x, py / dpi.y);
}

// pixel -> row
inline int KittyTerminal::row(int py) const {
    return py / dpi.y;
}

// pixel -> column
inline int KittyTerminal::column(int px) const {
    return px / dpi.x;
}

// clear
inline bool KittyTerminal::clear() {
	return write("\x1B[2J") > 0;
}

// showCursor
inline void KittyTerminal::showCursor(bool visible) 
{
	if( visible )
		write("\x1B[?25h");
	else
		write("\x1B[?25l");
}

// setAlternateMode (other code: ?47h / ?47l)
inline void KittyTerminal::setAlternateMode(bool enabled) 
{
	if( enabled )
		write("\x1B[?1049h");
	else
		write("\x1B[?1049l"); 
}

// addEventHandler
template<typename F> void KittyTerminal::addEventHandler(F&& f) {
	eventHandlers.emplace_back(std::forward<F>(f));
}

// instance shortcut
inline KittyTerminal* kitty_terminal() { 
    return KittyTerminal::Instance(); 
}

// SetColors
/*inline bool KittyTerminal::SetColors(uint8_t fg, uint8_t bg)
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
}*/

// ResetColors
/*inline void KittyTerminal::ResetColors()
{
	puts("\x1B[0m");
}*/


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

inline void KittyEvent::print(const char* end) const {
    return print(-1, -1, end);
}

inline void KittyEvent::print(int x, int y, const char* end) const {
    char move[32];

    if( x >= 0 && y >= 0 )
        snprintf(move, sizeof(move), MOVE_CURSOR, y+1, x+1);
    else
        move[0] = '\0';

    if( key() ) {
        if( mods != 0 )
            printf("%s%-11s  key=%s (%hhu)  mods=%s (0x%hhX)%s", move, type_str(), key_str(), keycode, mod_str(), mods, end);
        else
            printf("%s%-11s  key=%s (%hhu)%s", move, type_str(), key_str(), keycode, end);
    }
    else if( mouse() )
        printf("%s%-11s  btn=%hhu x=%hu y=%hu%s", move, type_str(), button, x, y, end);
    else
        printf("%s%-11s  type=%hhu%s", move, type_str(), type, end);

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

namespace ion {
    using namespace ion::kitty;
} 

#endif

