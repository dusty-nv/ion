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
	if( !parent && !renderInit() )
		return false;

	gfx->image->fill(0, 0, width, height, COLOR_BLACK + COLOR_LEVELS / 2);

	if( !renderMenu(0,0) )
		return false;

	if( !gfx->term->Map(gfx->image, KITTY_PNG) )
        return false;

    if( !gfx->term->Display(kitty_terminal()->cell(px, py), KITTY_FLUSH) );
		return false;

	x = px; y = py;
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
		gfx->font = Font::Load("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 40);
		if( !gfx->font ) return false;
	}
	
	if( (!width || !height) && !calcSize() )
		return false;

	if( width > gfx->image->width || height > gfx->image->height ) 
	{
		const bool init = !gfx->image->data;

		if( !gfx->image->Alloc(width, height, COLOR_LEVELS > 4 ? IMAGE_RGBA8 : IMAGE_RGBA4) )
			return false;

		if( init )
			kitty_menu_palette(gfx->image);
	}

	return true;
}

// render menu item
bool KittyMenu::renderMenu(int px, int py)
{
	if( px < 0 || py < 0 || px + width > gfx->image->width || py + height > gfx->image->height )
		return false;

	x = px; y = py;

	if( text.length() > 0 ) {
		py += gfx->font->text(gfx->image, px + padding, py + padding, 
			  				  COLOR_WHITE + COLOR_LEVELS - 1, text).y + padding;
	}

	for( auto item : items ) 
	{
		if( !item->renderMenu(px, py) )
			return false;

		py += item->GetHeight();
	}

	return true;
}

} // namespace ion

