/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty_menu.h>


namespace ion::kitty
{

// color palette
static constexpr uint8_t COLOR_LEVELS = 8; // 4 for 4-bit, 8 for 8-bit
static constexpr uint8_t COLOR_ALPHA = 0;
static constexpr uint8_t COLOR_WHITE = COLOR_ALPHA + 1;
static constexpr uint8_t COLOR_BLACK = COLOR_WHITE + COLOR_LEVELS;

static void kitty_menu_palette(Image* image) 
{
	image->setPalette(COLOR_ALPHA, 0, 0, 0, 0);
    image->setPalette(COLOR_WHITE, 255, 255, 255, 255);

    for( int n=0; n < COLOR_LEVELS; n++ ) {
        const uint8_t a = uint8_t((n+1) * 255 / COLOR_LEVELS);
        image->setPalette(COLOR_WHITE + n, 255, 255, 255, a);
        image->setPalette(COLOR_BLACK + n, 0, 0, 0, a);
    }
}

// Display
bool KittyMenu::Display(int px, int py)
{
	if( parent || !renderInit() )
		return false;

	// draw background
	gfx->image->fill(0, 0, width, height, COLOR_BLACK + COLOR_LEVELS / 2);

	// draw menu contents
	renderMenu(0,0);

	// transform coordinates
	KittyTerminal* term = kitty_terminal();

	const int2 cell = px < 0 ? int2(gfx->term->x, gfx->term->y) : term->cell(px, py);
	const int2 pixel = term->px(cell.x, cell.y);

	// encode + display image
	if( !gfx->term->Map(gfx->image, KITTY_PNG) )
		return false;
        
    if( !gfx->term->Display(cell, KITTY_FLUSH) )
		return false;

	x = pixel.x; y = pixel.y;
	flags |= MENU_VISIBLE;

	return true;
}

// pre-frame init
bool KittyMenu::renderInit()
{
	if( parent )
		return false;

	if( !gfx ) {
		setGraphics(new Graphics());
		gfx->image = new Image();
		gfx->term = new KittyImage(); 
		gfx->font = Font::Load("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 24);
		if( !gfx->font ) return false;
	}
	
	for( auto item : items )
		item->flags |= MENU_VISIBLE;

	if( !calcSize() )
		return false;

	if( width > gfx->image->width || height > gfx->image->height ) 
	{
		const bool init = !gfx->image->data;

		if( !gfx->image->Alloc(width * 2, height * 2, COLOR_LEVELS > 4 ? IMAGE_RGBA8 : IMAGE_RGBA4) )
			return false;

		if( init )
			kitty_menu_palette(gfx->image);
	}
	else if( width != gfx->image->width || height != gfx->image->height ) {
		gfx->image->fill(0, 0, gfx->image->width, gfx->image->height, COLOR_ALPHA);
	}

	return true;
}

// render menu item
bool KittyMenu::renderMenu(int px, int py)
{
	if( px < 0 || py < 0 || px + width > gfx->image->width || py + height > gfx->image->height )
		return false;

	x = px; y = py;

	if( text.length() > 0 ) 
	{
		const bool sub = (items.size() > 0); char str[64];

		if( sub )
			snprintf(str, sizeof(str), "%s %c", text.c_str(), 
					 items[0]->IsVisible() ? '>' : '^');

		const int indent = levelDepth() * padding;

		py += gfx->font->text(gfx->image, px + indent, py + padding, 
			  				  COLOR_WHITE, COLOR_LEVELS-2, 
							  sub ? str : text).y + padding * 2;
	}

	for( auto item : items ) 
	{
		if( item->IsHidden() )
			continue;
		
		//if( item == items[0] )
		//	py += padding;

		if( !item->renderMenu(px, py) )
			return false;

		py += item->GetHeight();
	}

	flags &= ~MENU_DIRTY;
	return true;
}

// Hide
bool KittyMenu::Hide()
{
	for( auto item : items )
		item->Hide();

	flags &= ~MENU_VISIBLE;

	if( parent )
		return true;
	
	if( !gfx || !gfx->term || !gfx->term->Remove() )
		return false;

	return true;
}

// Event
bool KittyMenu::Event(const KittyEvent& event)
{
	if( !IsVisible() || !event.mouse() )
		return false;

	KittyMenu* const root = GetRoot();

	// global coordinates
	int gx = x, gy = y;

	if( parent ) {	
		gx += root->x; gy += root->y;
	}

	// check pointer is within boundary
	if( event.x < gx || event.y < gy || event.x > gx + width || event.y > gy + height )
		return false;

	// see if handled by children
	for( auto item : items ) {
		if( item->Event(event) )
			goto return_true;
	}

	// toggle submenu expand/contract
	if( event.type == KITTY_MOUSE_UP && event.button == 0 ) {
		if( items.size() > 0 ) {
			if( items[0]->IsVisible() ) {
				for( auto item : items )
					item->Hide();
			}
			else {
				for( auto item : items )
					item->flags |= MENU_VISIBLE;
			}
		}
		else {
			if( flags & MENU_ACTIVE )
				flags &= ~MENU_ACTIVE;
			else {
				flags |= MENU_ACTIVE;
				if( parent && !(parent->flags & MENU_VALUE) )
					parent->value = value;
			}

			root->Hide();
		}

		flags |= MENU_DIRTY;
	}

return_true:
	if( root == this && IsVisible() && (recursiveFlags() & MENU_DIRTY) )
		Display(-1,-1);

	return true;
}

} // namespace ion

