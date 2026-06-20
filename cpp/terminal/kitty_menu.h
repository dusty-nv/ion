/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#ifndef __ION_KITTY_MENU_H__
#define __ION_KITTY_MENU_H__

#include <ion/kitty_element.h>
#include <ion/kitty_image.h>


namespace ion::kitty
{

/**
 * Context menus and selection drop-downs are rendered to image
 * and displayed in the terminal via Kitty Graphics Protocol.
 * 
 * Nested items are for building submenus from multiple options
 * and property value controls under a parent menu or container.
 */
class KittyMenu
{
public:
	inline KittyMenu(string_view text, KittyMenu* parent=NULL);
	inline KittyMenu(string_view text, uint flags, KittyMenu* parent=NULL);
	inline ~KittyMenu();

	inline void AddItem(KittyMenu* menu);
	inline KittyMenu* GetItem(uint index) const;
	inline uint GetNumItems() const;

	inline KittyMenu* GetParent() const;
	inline const string& GetText() const;

	inline uint GetWidth() const;
	inline uint GetHeight() const;
	inline uint GetFlags() const;

	bool Display(int px, int py);

private:
	struct Graphics {
		KittyImage* term;
		Image* image;
		Font* font;
	};

	Graphics* gfx;
	KittyMenu* parent;
	vector<KittyMenu*> items;
	string text;

	uint flags;
	uint width;
	uint height;
	uint x, y;

	static constexpr int padding = 5;

	bool renderInit();
	bool renderMenu(int px, int py);

	inline bool calcSize();
	inline void setGraphics(Graphics* gfx);
};

} // namespace ion

#include <ion/kitty_menu.hpp>

#endif

