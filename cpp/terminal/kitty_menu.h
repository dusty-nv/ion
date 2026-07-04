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
	MENU_ACTIVE = (1<<1),
	MENU_HIDDEN = (1<<2),
	MENU_DIRTY = (1<<3),
	MENU_VALUE = (1<<4),
	MENU_OPTION = (1<<5),
	MENU_CHECKBOX = (1<<6),
	MENU_EXPANDED = (1<<7),
	MENU_REQUIRED = (1<<8),
	MENU_PARENT = (1<<9),
	MENU_CHILD = (1<<10),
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

	bool Display(int px, int py);
	bool Event(const KittyEvent& event);
	bool Hide();

	inline KittyMenu* AddItem(KittyMenu* menu);
	inline KittyMenu* GetItem(uint index) const;
	inline KittyMenu* GetParent() const;
	inline KittyMenu* GetRoot();

	inline uint GetWidth() const;
	inline uint GetHeight() const;
	inline uint GetItems() const;

	inline int GetValue() const;
	inline void SetValue(int value);

	inline void* GetData() const;
	inline void SetData(void* data);

	inline const string& GetText() const;
	inline void SetText(string_view text);

	inline uint GetFlags(uint mods=0) const;
	inline void SetFlags(uint flags, uint mods=0);
	inline bool HasFlags(uint flags, uint mods=0) const;
	
	inline bool Hidden() const;
	inline bool Visible() const;
	inline bool Checked() const;
	inline bool Expanded() const;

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
	void* data;

	uint flags;
	uint width;
	uint height;

	int value;
	int x, y;

	bool renderInit();
	bool renderMenu(int px, int py);

	inline bool calcSize();
	inline uint levelIndent() const;
	inline void setGraphics(Graphics* gfx);

	static constexpr int padding = 10;	
};

} // namespace ion

#include <ion/kitty_menu.hpp>

#endif

