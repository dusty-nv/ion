/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/image.h>
#include <ion/font.h>
#include <ion/datetime.h>

#include <math.h>


namespace ion::image
{

//-----------------------------------------------------------------------------
// Palette test image
//-----------------------------------------------------------------------------
void image_palette_plot(Image* img, Font* font)
{
    // Setup palette: indices layout:
    // 0 = background (transparent)
    // 1 = white opaque
    // 2..(2+ALPHA_LEVELS-1) = red with multi alpha levels
    // 8.. = green opaque etc.
    const int COLOR_LEVELS = (img->flags & IMAGE_UINT4) ? 4 : 8; 
    const int COLOR_ALPHA = 0;
    const int COLOR_WHITE = COLOR_ALPHA + 1;
    const int COLOR_GREEN = COLOR_WHITE + 1; 
    const int COLOR_RED = COLOR_GREEN + COLOR_LEVELS;

    img->setPalette(COLOR_ALPHA, 0, 0, 0, 0);
    img->setPalette(COLOR_WHITE, 255, 255, 255, 255);

    for( int i=0; i < COLOR_LEVELS; i++ ) {
        //const uint8_t a = (uint8_t)((i * 255) / (COLOR_LEVELS-1));
        const uint8_t a = uint8_t((i+1) * 255 / COLOR_LEVELS);
        img->setPalette(COLOR_GREEN + i, 50, 180, 50, a);
        img->setPalette(COLOR_RED + i, 220, 50, 50, a);
    }

    // chart layout
    const int4 pad(50, 20, img->width-20, img->height-50);
    const int4 plot(pad.x+10, pad.y+10, pad.z-pad.x-10, pad.w-pad.y-30);

    const float axes_width = 2.0;
    const float line_width = 3.0;

    img->fill(COLOR_ALPHA);

    // axes (opaque white)
    img->line(pad.x, pad.w, pad.z, pad.w, axes_width, COLOR_WHITE);
    img->line(pad.x, pad.y, pad.x, pad.w, axes_width, COLOR_WHITE);

    for( int y=80; y < pad.w; y += 80 )
        img->line(pad.x, y, pad.z, y, axes_width, COLOR_GREEN);

    // labels
    if( font != NULL ) {
        const char* str = "Test Plot";
        const int width = img->width / 2 - font->width(str) / 2;
        font->text(img, width, 5, COLOR_GREEN, COLOR_LEVELS, str);
    }

    // dataset: periodic sine wave
    const int N = 400;
    float xs[N], ys[N];

    for( int i=0; i<N; i++) { 
        xs[i] = (float)i / (N - 1); 
        ys[i] = 0.5f + 0.4f * sinf(xs[i] * 6.2831853f * 2.0f + ion::apptime() * ion::NS_TO_SEC); 
    }

    for( int i=1; i < N; i++ ) {
        int x0 = plot.x + (int)(xs[i-1]* (plot.z - 1) + 0.5f);
        int y0 = plot.y + (int)((1.0f - ys[i-1]) * (plot.w - 1) + 0.5f);
        int x1 = plot.x + (int)(xs[i]* (plot.z - 1) + 0.5f);
        int y1 = plot.y + (int)((1.0f - ys[i]) * (plot.w - 1) + 0.5f);
        img->line(x0, y0, x1, y1, line_width, COLOR_GREEN, COLOR_LEVELS);
    }
}

} // namespace ion



