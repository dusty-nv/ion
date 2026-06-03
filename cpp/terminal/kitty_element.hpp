/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_ELEMENT_HPP__
#define __ION_KITTY_ELEMENT_HPP__

#include <ion/kitty.h>


namespace ion::kitty
{

// escape sequences
#define MOVE_CURSOR "\x1B[%i;%iH"
#define ERASE_CELLS "\x1B[%iX"
#define ERASE_AFTER "\x1B[0K"
#define ERASE_BEFORE "\x1B[1K"


inline KittyElement::KittyElement() : stream(NULL), streamOwner(false) {

}

inline KittyElement::~KittyElement() {
	setOutputStream(nullptr);
}

inline int KittyElement::move(int x, int y) {
	return print(MOVE_CURSOR, y+1, x+1);
}

inline int KittyElement::move(const int2& pos) {
	return move(pos.x, pos.y);
}

/*inline int KittyElement::move(int x, int y) 
{
	const bool xp = (x > 0);
	const bool yp = (y > 0);

	if( x && y ) {
		if( xp && yp )
			return print("\x1B[%iB\x1B[%iD", x, y);
		else if( xp )
			return print("\x1B[%iB\x1B[%iC", x, -y);
		else if( yp )
			return print("\x1B[%iA\x1B[%iD", -x, y);
		else
			return print("\x1B[%iA\x1B[%iC", -x, -y);
	}
	else if( x ) {
		if( xp )
			return print("\x1B[%iB", x);
		else
			return print("\x1B[%iA", -x);
	}
	else if( y ) {
		if( yp )
			return print("\x1B[%iD", y);
		else
			return print("\x1B[%iC", -y);
	}

	return 0;
}*/

inline int KittyElement::erase(int columns) {
	return print(ERASE_CELLS, columns);
}

inline int KittyElement::erase(int x, int y, int c) {
	return print(MOVE_CURSOR ERASE_CELLS, y+1, x+1, c);
}

inline int KittyElement::erase(const int2& pos, int c) {
	return erase(pos.x, pos.y, c);
}

inline int KittyElement::eraseAfter() {
	return puts(ERASE_AFTER);
}

inline int KittyElement::eraseAfter(int x, int y) {
	return print(MOVE_CURSOR ERASE_AFTER, y+1, x+1);
}

inline int KittyElement::eraseAfter(const int2& pos) {
	return eraseAfter(pos.x, pos.y);
}

inline int KittyElement::eraseBefore() {
	return puts(ERASE_BEFORE);
}

inline int KittyElement::eraseBefore(int x, int y) {
	return print(MOVE_CURSOR ERASE_BEFORE, y+1, x+1);
}

inline int KittyElement::eraseBefore(const int2& pos) {
	return eraseBefore(pos.x, pos.y);
}

inline int KittyElement::put(const char c, size_t repeat) {
	return outputStream()->put(c, repeat);
}

inline int KittyElement::put(int x, int y, const char c, size_t repeat) {
	return move(x,y) + outputStream()->put(c, repeat);
}

inline int KittyElement::put(const int2& pos, const char c, size_t repeat) {
	return put(pos.x, pos.y, c, repeat);
}

inline int KittyElement::puts(const char* data, size_t size, size_t repeat) {
	return outputStream()->puts(data, size, repeat);
}

inline int KittyElement::puts(int x, int y, const char* data, size_t size, size_t repeat) {
	return move(x,y) + outputStream()->puts(data, size, repeat);
}

inline int KittyElement::puts(const int2& pos, const char* data, size_t size, size_t repeat) {
	return puts(pos.x, pos.y, data, size, repeat);
}

inline int KittyElement::print(const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	const int res = outputStream()->printv(fmt, args);
	va_end(args);

	return res;
}

inline int KittyElement::print(int x, int y, const char* fmt, ...)
{
	int res = move(x,y);
	va_list args;
	va_start(args, fmt);
	res += outputStream()->printv(fmt, args);
	va_end(args);

	return res;
}

inline int KittyElement::print(const int2& pos, const char* fmt, ...)
{
	int res = move(pos);
	va_list args;
	va_start(args, fmt);
	res += outputStream()->printv(fmt, args);
	va_end(args);

	return res;
}

inline int KittyElement::write(const char* data, size_t size) {
	return outputStream()->write(data, size);
}

inline int KittyElement::flush() {
	return outputStream()->flush();
}

inline OutputStream* KittyElement::outputStream()
{ 
	if( !stream )
	{
		KittyTerminal* term = KittyTerminal::Instance();

		if( !term )
			setOutputStream(4096);
		else
			setOutputStream(term->outputStream(), false);
	}

	return stream; 
}

inline void KittyElement::setOutputStream(OutputStream* stream_, bool owner)
{
	if( stream != NULL && streamOwner )
		delete stream;

	stream = stream_;
	streamOwner = owner;
}

inline void KittyElement::setOutputStream(size_t capacity)
{
	setOutputStream(new OutputStream(fileno(stdout), capacity), true);
}

} // namespace ion

#endif
