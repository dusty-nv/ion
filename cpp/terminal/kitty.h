/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_TERMINAL_H_
#define __ION_KITTY_TERMINAL_H_

#include <ion/kitty_event.h>
#include <ion/kitty_image.h>
#include <ion/kitty_style.h>

#include <functional>


// Forward declarations
struct termios;


namespace ion::kitty
{

/**
 * Kitty status/error codes
 */
enum KittyStatus
{
	KITTY_OK = 1,
	KITTY_EXIT = -2,
	KITTY_ERROR = -1,
	KITTY_TIMEOUT = 0
};

/**
 * Kitty terminal for graphical console applications
 * with support for image transport and interactive input.
 */
class KittyTerminal
{
public:
	KittyTerminal( bool init=false );
	~KittyTerminal();

	bool Init();
	bool Restore();
	
	// input events
	int PollEvents(int timeout=-1);
	int DispatchEvent(const KittyEvent& event);
	
	template<typename F> void AddEventHandler(F&& f);

	// window dimensions
	inline uint GetRows() const;
	inline uint GetColumns() const;

	inline uint GetWidth() const;
	inline uint GetHeight() const;

	// shape drawing
	inline void DrawRect(int x, int y, int width, int height,
						 uint8_t foreground=COLOR_DEFAULT,
						 uint8_t background=COLOR_DEFAULT,
						 uint8_t style=STYLE_DEFAULT);

	// colors
	inline bool SetColors(uint8_t foreground, uint8_t background);
	inline void ResetColors();

	// buffered output
	inline uint put(char c, uint repeat=1);
	inline uint put(wchar_t c, uint repeat=1);
	inline uint put(const char* str, size_t len=0);
	inline uint print(const char* fmt, ...);

	inline void Flush();
	static bool VerifyCaps();
	
	// immediate output
	inline static void Clear();
	inline static void Write(const char* str, size_t len=0);

	inline static void ShowCursor(bool visible);
	inline static void SetPosition(int x, int y);
	inline static void SetAlternateMode(bool enabled);

	static inline KittyTerminal* Instance() { return instance; }
	
protected:
	static KittyTerminal* instance;

	// termio settings
	termios* termRaw;
	termios* termOrg;

	// window dims
	uint width;
	uint height;
	uint rows;
	uint cols;

	// output
	uint outputLen;
	char outputBuffer[16384];

	// input
	uint inputStatus;
	uint inputStart;
	uint inputEnd;
	char inputBuffer[16384];

	int readInput(int timeout);
	int readInput(int timeout, char* out, size_t size);
	
	// events
	size_t parse_csi_key(const char* buf, size_t len, size_t pos);
	size_t parse_ascii_key(const char* buf, size_t len, size_t pos);
	size_t parse_kitty_key(const char* buf, size_t len, size_t pos);
	size_t parse_mouse_sgr(const char* buf, size_t len, size_t pos);
	size_t parse_escape_code(const char* buf, size_t len, size_t pos);

	std::vector<std::function<void(const KittyEvent&)>> eventHandlers;
};

} // namespace ion

#include <ion/kitty.hpp>

#endif

