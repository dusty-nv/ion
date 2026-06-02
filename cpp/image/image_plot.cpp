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

    // clear background index 0
    img->fill(COLOR_ALPHA);

    // axes (opaque white)
    for( int x=50; x <= img->width-20; x++ ) 
        img->setPixel(x, img->height-50, COLOR_WHITE);

    for( int y=20; y <= img->height-50; y++ ) 
        img->setPixel(50, y, COLOR_WHITE);

    for( int gx=100; gx < img->width-20; gx+=100 ) 
        img->setPixel(gx, 20, COLOR_GREEN + 1);

    for( int gy=80; gy < img->height-50; gy+=80 ) 
        for( int x=50; x <= img->width-20; x++) 
            img->setPixel(x, gy, COLOR_GREEN + float(gy) / float(img->height - 50) * COLOR_LEVELS);
            //img->setPixel(x, gy, COLOR_GREEN + 1);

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

    int px0 = 60, py0 = 30, plot_w = img->width-80, plot_h = img->height-100;

    // draw pairwise segments with AA
    for( int i=1; i < N; i++ ) {
        int x0 = px0 + (int)(xs[i-1]* (plot_w - 1) + 0.5f);
        int y0 = py0 + (int)((1.0f - ys[i-1]) * (plot_h - 1) + 0.5f);
        int x1 = px0 + (int)(xs[i]* (plot_w - 1) + 0.5f);
        int y1 = py0 + (int)((1.0f - ys[i]) * (plot_h - 1) + 0.5f);
        img->line(x0, y0, x1, y1, 3.0, COLOR_GREEN, COLOR_LEVELS);
    }
}

} // namespace ion



