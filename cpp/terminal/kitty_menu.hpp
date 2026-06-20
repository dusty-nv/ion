/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_MENU_HPP__
#define __ION_KITTY_MENU_HPP__

#include <ion/kitty_menu.h>
#include <ion/font.h>


namespace ion::kitty
{

// constructors / destructor
inline KittyMenu::KittyMenu(string_view text, KittyMenu* parent) : KittyMenu(text, 0, parent)  {}

inline KittyMenu::KittyMenu(string_view text, uint flags, KittyMenu* parent) :
							parent(parent), flags(flags), text(text),
							gfx(NULL), width(0), height(0), x(0), y(0)  {}

inline KittyMenu::~KittyMenu() 
{
	for( auto item : items )
		SAFE_DELETE(item);

	if( gfx && !parent ) {
		SAFE_DELETE(gfx->font);
		SAFE_DELETE(gfx->image);
		SAFE_DELETE(gfx->term);
		SAFE_DELETE(gfx);
	}
}

// submenu items
inline void KittyMenu::AddItem(KittyMenu* item) 		{ items.push_back(item); }
inline KittyMenu* KittyMenu::GetItem(uint index) const 	{ return items[index]; }
inline uint KittyMenu::GetNumItems() const 				{ return items.size(); }
inline KittyMenu* KittyMenu::GetParent() const			{ return parent; }

// property dimensions
inline const string& KittyMenu::GetText() const			{ return text; }
inline uint KittyMenu::GetWidth() const					{ return width; }
inline uint KittyMenu::GetHeight() const				{ return height; }

// flags (with inheritance)
inline uint KittyMenu::GetFlags() const {
	return flags | (parent ? parent->GetFlags() : 0);
}

// get graphics context from parent
inline void KittyMenu::setGraphics(KittyMenu::Graphics* graphics) {
	for( auto item : items ) item->gfx = graphics;
	gfx = graphics;
}

// calculate menu dimensions
inline bool KittyMenu::calcSize() {
	width = 0; height = 0; 

	for( auto item : items ) {
		if( !item->calcSize() ) return false;
		width = ion::max(width, item->width);
		height += item->height;
	}

	if( gfx ) {
		width = ion::max(width, gfx->font->width(text));
		height += gfx->font->height(text);
	}

	if( !width || !height )
		return false;

	width += padding * 2;
	height += padding * 2;

	return true;
}

} // namespace ion

#endif

