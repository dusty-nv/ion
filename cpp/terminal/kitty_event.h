/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_EVENT_H_
#define __ION_KITTY_EVENT_H_

#include <ion/config.h>


namespace ion::kitty
{

/**
 * Input event types
 */
enum EventType
{
    KITTY_KEY = 1,
    KITTY_MOUSE_MOVE,
    KITTY_MOUSE_DOWN,
    KITTY_MOUSE_UP,
    KITTY_WHEEL_UP,
    KITTY_WHEEL_DOWN,
    KITTY_WHEEL_LEFT,
    KITTY_WHEEL_RIGHT
};

/**
 * Special key codes
 */
enum KeyCode
{
    // Page keys
    KEY_HOME = 1, KEY_INSERT, KEY_DELETE, KEY_END,
    KEY_PAGE_UP, KEY_PAGE_DOWN,

    // Arrow keys
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,

    // Function keys (11..24)
    KEY_F1 = 11, KEY_F2, KEY_F3,
    KEY_F4, KEY_F5, KEY_F6 = 17,
    KEY_F7, KEY_F8, KEY_F9,
    KEY_F10, KEY_F11 = 23, KEY_F12,

    // Tilde keys
    KEY_ESCAPE = 27, KEY_ENTER,
    KEY_TAB, KEY_BACKSPACE,

    // Mod keys
    KEY_SHIFT = 1, KEY_ALT = 2, KEY_CTRL = 4,
    KEY_CAPSLOCK = 64, KEY_NUMLOCK = 128,
};


/**
 * Kitty input event from mouse/keyboard
 */
struct KittyEvent 
{
    inline KittyEvent(uint8_t type, uint8_t keycode, uint8_t mods);
    inline KittyEvent(uint8_t type, uint8_t button, uint16_t x, uint16_t y);
    
    uint8_t type;

    union {
        struct {
            uint8_t keycode;
            uint8_t mods; 
        };

        struct {
            uint8_t button; // left=0, middle=1, right=2
            uint16_t x;
            uint16_t y;
        };
    };

    inline bool alt() const;
    inline bool ctrl() const;
    inline bool shift() const;
    
    inline bool key() const;
    inline bool key(uint8_t key) const;

    inline bool mouse() const;
    //inline bool mouseOver() const;
        
    inline const char* key_str() const;
    inline static const char* key_str(uint8_t key);

    inline const char* mod_str() const;
    inline static const char* mod_str(uint8_t mods);

    inline const char* type_str() const;
    inline static const char* type_str(uint8_t type);

    inline void print(const char* end="\r\n") const;
    inline void print(int x, int y, const char* end="\r\n") const;
};

} // namespace ion

#endif

