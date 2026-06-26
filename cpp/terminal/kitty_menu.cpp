/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty_menu.h>


namespace ion::kitty
{

// color palette
static constexpr uint8_t COLOR_LEVELS = 8; // 4 or 8 bits (16 vs 256 colors total)
static constexpr uint8_t COLOR_DARKEN = COLOR_LEVELS - COLOR_LEVELS / 4; // shaded 
static constexpr uint8_t COLOR_ALPHA = 0;
static constexpr uint8_t COLOR_WHITE = COLOR_ALPHA + 1;
static constexpr uint8_t COLOR_BLACK = COLOR_WHITE + COLOR_LEVELS;
static constexpr uint8_t COLOR_GREEN = COLOR_BLACK + COLOR_LEVELS;
static constexpr uint8_t COLOR_ORANGE = COLOR_GREEN + COLOR_LEVELS;
static constexpr uint8_t COLOR_RED = COLOR_ORANGE + COLOR_LEVELS;

static void kitty_menu_palette(Image* image) 
{
	image->setPalette(COLOR_ALPHA, 0, 0, 0, 0);
    image->setPalette(COLOR_WHITE, 255, 255, 255, 255);

    for( int n=0; n < COLOR_LEVELS; n++ ) {
        const uint8_t a = uint8_t((n+1) * 255 / COLOR_LEVELS);
        image->setPalette(COLOR_WHITE + n, 255, 255, 255, a);
        image->setPalette(COLOR_BLACK + n, 0, 0, 0, a);
		image->setPalette(COLOR_GREEN + n, 25, 180, 75, a);
		image->setPalette(COLOR_ORANGE + n, 220, 120, 0, a);
        image->setPalette(COLOR_RED + n, 220, 50, 50, a);
    }
}

// Display
bool KittyMenu::Display(int px, int py)
{
	if( !renderInit() )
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

	flags &= ~MENU_HIDDEN;

	if( items.size() )
		flags |= MENU_EXPANDED;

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
	
	if( width < gfx->image->width )
		gfx->image->fill(width, 0, gfx->image->width, gfx->image->height, COLOR_ALPHA);

	if( height < gfx->image->height )
		gfx->image->fill(0, height, gfx->image->width, gfx->image->height, COLOR_ALPHA);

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
		const int2 size = gfx->font->text(gfx->image, px + levelIndent(), py + padding, 
										  COLOR_WHITE, COLOR_LEVELS, text);

		if( flags & (MENU_PARENT | MENU_CHECKBOX) ) 
		{
			const int cx = px - padding - size.y + width;
			const int cy = py + padding;
			const int ck = 2;
			
			if( flags & MENU_CHECKBOX ) {
				gfx->image->rect(cx, cy, cx + size.y, cy + size.y,
								COLOR_GREEN, value > 0 ? COLOR_LEVELS : 0,
								COLOR_WHITE, COLOR_DARKEN, ck);
			}
			else {
				const int dp = size.y * 0.2f;
				const int dw = size.y - dp * 2;
				const int dx = cx + dp;
				const int dy = cy + dp;

				if( flags & MENU_EXPANDED ) {
					const int2 pt[] = {{dx, dy}, {dx + dw / 2, dy + dw}, {dx + dw, dy}};
					gfx->image->lines(pt, 3, ck, COLOR_WHITE, COLOR_DARKEN);
				}
				else {
					const int2 pt[] = {{dx, dy}, {dx + dw, dy + dw / 2}, {dx, dy + dw}};
					gfx->image->lines(pt, 3, ck, COLOR_WHITE, COLOR_DARKEN);
				}
			}
		}

		py += size.y + padding * 2;
	}

	if( HasFlags(MENU_PARENT | MENU_EXPANDED) ) 
	{
		for( auto item : items ) 
		{
			if( item->flags & MENU_HIDDEN )
				continue;

			if( !item->renderMenu(px, py) )
				return false;

			py += item->GetHeight();
		}
	}

	flags &= ~MENU_DIRTY;
	return true;
}

// Hide
bool KittyMenu::Hide()
{
	flags |= MENU_HIDDEN;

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

	// transform global coordinates
	KittyMenu* root = GetRoot();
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
		if( flags & MENU_PARENT ) {
			if( flags & MENU_EXPANDED )
				flags &= ~MENU_EXPANDED;
			else
				flags |= MENU_EXPANDED;
		}
		else {
			if( flags & MENU_CHECKBOX )
				value = value > 0 ? 0 : 1;
			else if( flags & MENU_ACTIVE )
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
	if( root == this && IsVisible() && HasFlags(MENU_DIRTY, MENU_CHILD) )
		Display(-1,-1);

	return true;
}

} // namespace ion

