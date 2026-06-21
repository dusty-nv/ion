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
 * Menu state/config flags
 */
enum MenuFlags
{
	MENU_VISIBLE = (1<<1),
	MENU_ACTIVE = (1<<2),
	MENU_DIRTY = (1<<3),
	MENU_VALUE = (1<<4),
};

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
	inline KittyMenu(string_view text, KittyMenu* parent);
	inline KittyMenu(string_view text, uint flags=0, KittyMenu* parent=NULL);
	inline KittyMenu(string_view text, int value, uint flags=0, KittyMenu* parent=NULL);
	
	inline KittyMenu();
	inline ~KittyMenu();

	inline KittyMenu* AddItem(KittyMenu* menu);
	inline KittyMenu* GetItem(uint index) const;
	inline uint GetNumItems() const;

	inline int GetValue() const;
	inline const string& GetText() const;

	inline KittyMenu* GetParent() const;
	inline KittyMenu* GetRoot();

	inline uint GetWidth() const;
	inline uint GetHeight() const;
	inline uint GetFlags() const;

	inline bool IsVisible() const;
	inline bool IsHidden() const;

	bool Event(const KittyEvent& event);
	bool Display(int px, int py);
	bool Hide();
	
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

	int value;
	int x, y;

	static constexpr int padding = 10;

	bool renderInit();
	bool renderMenu(int px, int py);

	inline bool calcSize();
	inline uint levelDepth() const;
	inline uint recursiveFlags() const;
	inline void setGraphics(Graphics* gfx);
};

} // namespace ion

#include <ion/kitty_menu.hpp>

#endif

