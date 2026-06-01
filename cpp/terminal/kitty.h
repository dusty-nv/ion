/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_TERMINAL_H_
#define __ION_KITTY_TERMINAL_H_

#include <ion/kitty_element.h>
#include <ion/kitty_event.h>
#include <ion/kitty_image.h>

#include <functional>


struct termios;  // forward declarations


namespace ion::kitty
{

/**
 * Kitty status/error codes
 */
enum KittyStatus
{
	KITTY_OK = 1,
	KITTY_INIT = -3,
	KITTY_EXIT = -2,
	KITTY_ERROR = -1,
	KITTY_TIMEOUT = 0
};

/**
 * Kitty terminal for graphical console applications
 * with support for image transport and interactive input.
 */
class KittyTerminal : public KittyElement
{
public:
	KittyTerminal( bool init=false );
	~KittyTerminal();

	// init/restore
	bool init();
	bool restore();
	bool verify();
	bool clear();

	// input events
	int pollEvents(int timeout=-1);
	int dispatchEvent(const KittyEvent& event);
	
	template<typename F> void addEventHandler(F&& f);

	// window dimensions
	inline int width() const;
	inline int height() const;

	inline int rows() const;
	inline int columns() const;

	// coordinate space conversion
	inline int row(int py) const;
	inline int column(int px) const;

	inline int2 px(int cx, int cy) const;
	inline int2 cell(int px, int py) const;
	
	// global terminal settings
	inline void showCursor(bool visible);
	inline void setAlternateMode(bool enabled);

	static inline KittyTerminal* Instance() { return instance; }
	
protected:
	static KittyTerminal* instance;

	// window dims
	int2 pixels;
	int2 cells;
	int2 dpi;
	
	// termio settings
	termios* termRaw;
	termios* termOrg;

	// input events
	typedef std::function<void(const KittyEvent&)> EventHandler;
	std::vector<EventHandler> eventHandlers;
	InputStream eventStream;
	KittyStatus eventStatus;

	size_t parse_csi_key(const char* buf, size_t len, size_t pos);
	size_t parse_ascii_key(const char* buf, size_t len, size_t pos);
	size_t parse_kitty_key(const char* buf, size_t len, size_t pos);
	size_t parse_kitty_msg(const char* buf, size_t len, size_t pos);
	size_t parse_mouse_sgr(const char* buf, size_t len, size_t pos);
	size_t parse_escape_code(const char* buf, size_t len, size_t pos);
};

} // namespace ion

#include <ion/kitty.hpp>

#endif

