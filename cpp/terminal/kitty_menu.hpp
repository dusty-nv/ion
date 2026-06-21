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
inline KittyMenu::KittyMenu() : KittyMenu({}, 0U, nullptr)  {}

inline KittyMenu::KittyMenu(string_view text, KittyMenu* parent) : KittyMenu(text, 0U, parent)  {}

inline KittyMenu::KittyMenu(string_view text, uint flags, KittyMenu* parent) :
							parent(parent), text(text), value(-1), flags(flags),  
							gfx(NULL), width(0), height(0), x(0), y(0) {
	if( parent ) 
		parent->items.push_back(this);
}

inline KittyMenu::KittyMenu(string_view text, int value, uint flags, KittyMenu* parent) :
					parent(parent), text(text), value(value), flags(flags | MENU_VALUE), 
					gfx(NULL), width(0), height(0), x(0), y(0) {
	if( parent ) 
		parent->items.push_back(this);
}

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
inline KittyMenu* KittyMenu::AddItem(KittyMenu* item) 	{ item->parent = this; items.push_back(item); return item; }
inline KittyMenu* KittyMenu::GetItem(uint index) const 	{ return items[index]; }
inline uint KittyMenu::GetNumItems() const 				{ return items.size(); }
inline KittyMenu* KittyMenu::GetParent() const			{ return parent; }

// property value
inline int KittyMenu::GetValue() const					{ return value; }
inline const string& KittyMenu::GetText() const			{ return text; }

// layout dimensions
inline uint KittyMenu::GetWidth() const					{ return width; }
inline uint KittyMenu::GetHeight() const				{ return height; }

// visibility flags
inline bool KittyMenu::IsVisible() const 				{ return (flags & MENU_VISIBLE); }
inline bool KittyMenu::IsHidden() const  				{ return !IsVisible(); }

// get root menu item
inline KittyMenu* KittyMenu::GetRoot() {
	if( parent ) return parent->GetRoot();
	else return this;
}

// flags (with inheritance)
inline uint KittyMenu::GetFlags() const {
	return flags | (parent ? parent->GetFlags() : 0);
}

// flags (with recursion)
inline uint KittyMenu::recursiveFlags() const {
	uint flags = this->flags;
	for( auto item : items )
		flags |= item->recursiveFlags();
	return flags;
}

// indentation heirarchy depth
inline uint KittyMenu::levelDepth() const {
	if( !parent ) return 0;
	else return parent->levelDepth() + 1;
}

// get graphics context from parent
inline void KittyMenu::setGraphics(KittyMenu::Graphics* graphics) {
	for( auto item : items ) item->setGraphics(graphics);
	gfx = graphics;
}

// calculate menu dimensions
inline bool KittyMenu::calcSize() {
	width = 0; height = 0; 

	for( auto item : items ) {
		if( item->IsHidden() ) continue;
		if( !item->calcSize() ) continue;
		width = ion::max(width, item->width);
		height += item->height;
	}

	if( gfx && text.length() > 0 ) {
		const uint tw = gfx->font->width(text) + (items.size() > 0 ? gfx->font->width(" >") : 0);
		width = ion::max(width, tw + padding * (levelDepth() + 1));
		height += gfx->font->height(text) + padding * 2;
	}

	if( !width || !height )
		return false;

	return true;
}

} // namespace ion

#endif

