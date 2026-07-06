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
							gfx(NULL), data(NULL), width(0), height(0), x(0), y(0) {
	if( parent ) 
		parent->AddItem(this);

	if( flags & MENU_CHECKBOX ) {
		flags |= MENU_VALUE; value = 0;
	}
}

inline KittyMenu::KittyMenu(string_view text, int value, uint flags, KittyMenu* parent) :
					parent(parent), text(text), value(value), flags(flags | MENU_VALUE), 
					gfx(NULL), data(NULL), width(0), height(0), x(0), y(0) {
	if( parent ) 
		parent->AddItem(this);
}

inline KittyMenu::~KittyMenu() 
{
	for( auto item : items )
		SAFE_DELETE(item);

	if( gfx && !parent ) {
		SAFE_RELEASE(gfx->font);
		SAFE_DELETE(gfx->image);
		SAFE_DELETE(gfx->term);
		SAFE_DELETE(gfx);
	}
}

// submenu items
inline uint KittyMenu::GetItems() const 				{ return items.size(); }
inline KittyMenu* KittyMenu::GetItem(uint index) const 	{ return items[index]; }
inline KittyMenu* KittyMenu::GetParent() const			{ return parent; }

// property value
inline int KittyMenu::GetValue() const					{ return value; }
inline void KittyMenu::SetValue(int val)				{ value = val; }

// data pointer
inline void* KittyMenu::GetData() const					{ return data; }
inline void KittyMenu::SetData(void* ptr)				{ data = ptr; }

// text label
inline const string& KittyMenu::GetText() const			{ return text; }
inline void KittyMenu::SetText(string_view str)			{ text = str; }

// layout dimensions
inline uint KittyMenu::GetWidth() const					{ return width; }
inline uint KittyMenu::GetHeight() const				{ return height; }

// visibility flags
inline bool KittyMenu::Visible() const 					{ return !Hidden(); }
inline bool KittyMenu::Hidden() const  					{ return HasFlags(MENU_HIDDEN, MENU_PARENT) || !gfx; }
inline bool KittyMenu::Expanded() const					{ return HasFlags(MENU_PARENT | MENU_EXPANDED); }
inline bool KittyMenu::Checked() const					{ return HasFlags(MENU_CHECKBOX) && (value > 0); }

// add submenu items
inline KittyMenu* KittyMenu::AddItem(KittyMenu* item) { 
	this->flags |= MENU_PARENT; 
	item->flags |= MENU_CHILD;
	item->parent = this; 
	items.push_back(item);
	return item; 
}

// get root menu item
inline KittyMenu* KittyMenu::GetRoot() {
	if( parent ) return parent->GetRoot();
	else return this;
}

// flags (with recursion)
inline uint KittyMenu::GetFlags(uint mods) const {
	uint flags = this->flags;

	if( mods & MENU_CHILD ) {
		for( auto item : items ) {
			const uint x = item->GetFlags(mods & ~MENU_PARENT);
			if( mods & MENU_REQUIRED ) flags &= x;
			else flags |= x;
		}
	}

	if( (mods & MENU_PARENT) && parent ) {
		const uint x = parent->GetFlags(mods & ~MENU_CHILD);
		if( mods & MENU_REQUIRED ) flags &= x;
		else flags |= x;
	}
	
	return flags;
}

// enable/disable flags
inline void KittyMenu::SetFlags(uint x, uint mods) {
	flags = x;

	if( mods & MENU_CHILD ) {
		for( auto item : items )
			item->SetFlags(x, mods & ~MENU_PARENT);
	}

	if( (mods & MENU_PARENT) && parent )
		parent->SetFlags(x, mods & ~MENU_CHILD);
}

// check inherited flag values
inline bool KittyMenu::HasFlags(uint x, uint mods) const {
	return (GetFlags(mods) & x) == x;
}

// indentation heirarchy depth
inline uint KittyMenu::levelIndent() const {
	if( !parent ) return 0;
	else return parent->levelIndent() + padding;
}

// calculate menu dimensions
inline bool KittyMenu::calcSize() {
	width = 0; height = 0; 

	if( Expanded() ) {
		for( auto item : items ) {
			if( item->flags & MENU_HIDDEN ) continue;
			if( !item->calcSize() ) continue;
			width = ion::max(width, item->width);
			height += item->height;
		}

		for( auto item : items ) {
			if( item->flags & (MENU_PARENT | MENU_CHECKBOX) )
				item->width = width; // right align drop-down
		}
	}

	if( gfx && text.length() > 0 ) {
		const uint h = gfx->font->height(text);
		const uint s = flags & (MENU_PARENT | MENU_CHECKBOX) ? h + padding : 0;
		const uint w = gfx->font->width(text) + levelIndent() + padding + s;

		width = ion::max(width, w); 
		height += h + padding * 2;
	}

	if( !width || !height )
		return false;

	return true;
}

// set graphics context from parent
inline void KittyMenu::setGraphics(KittyMenu::Graphics* graphics) {
	for( auto item : items ) item->setGraphics(graphics);
	gfx = graphics;
}

} // namespace ion

#endif

