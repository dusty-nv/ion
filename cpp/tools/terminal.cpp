/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/image.h>
#include <ion/font.h>
#include <ion/argparse.h>
#include <ion/filesystem.h>


using namespace ion::kitty;
using namespace ion::image;


void onEvent(const KittyEvent& event)
{
    event.print();
}


int main(int argc, char * argv[]) 
{
    auto parser = argparse::ArgumentParser().description("Kitty Graphics Protocol for rendering images in terminal");

    parser.add_argument("--load").help("Load image from file");
    parser.add_argument("--load-width").type<int>().def(0).help("Resize the image to this width (in pixels)");
    parser.add_argument("--load-height").type<int>().def(0).help("Resize the image to this height (in pixels)");

    parser.add_argument("--plot").action(argparse::store_true).help("Plot an animated test image");
    parser.add_argument("--plot-width").type<int>().def(800).help("Width of the test plot (in pixels)");
    parser.add_argument("--plot-height").type<int>().def(400).help("Height of the test plot (in pixels)");

    parser.add_argument("-x").type<int>().def(2).help("X coordinate to display the image at");
    parser.add_argument("-y").type<int>().def(2).help("Y coordinate to display the image at");
    
    parser.add_logging();

    auto args = parser.parse_args(argc, argv);

    // setup terminal
    KittyTerminal term(true);

    term.addEventHandler(onEvent);
    //term.addEventHandler(std::bind_front(&MyStruct::onEvent, &s));

    int x = args.get_value<int>("x"), x2 = 0;
    int y = args.get_value<int>("y"), y2 = 0;

    // load/display image
    if( args.get("load") )
    {
        KittyImage img;

        if( !img.Load(args.get_value("load"), args.get_value<int>("load_width"), args.get_value<int>("load_height")) )
            return 1;

        img.Display(x, y);

        const int2 cells = term.cell(img.width, img.height);
        term.print(x, y + cells.y + 1, "%s (%ux%u px)", ion::basename(args.get_value("load")).c_str(), img.width, img.height);

        x += cells.x + 2;
        y2 = y + cells.y + 3;
    }

    // test plot
    Font* font = NULL;
    Image* imgPlot = NULL;
    KittyImage kittyPlot;

    if( args.get_value<bool>("plot") )
    {
        imgPlot = Image::Create(args.get_value<int>("plot_width"), args.get_value<int>("plot_height"), IMAGE_RGBA4);

        if( !imgPlot )
            return 1;

        font = Font::Load("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 40.0);

        if( !font )
            return 1;
    }

    term.move(x2, y2);

    double rates[] = {0,0,0,0};
    double times[] = {0,0,0,0,0};
    int iterations = 0;

    // poll for events
    while(true)
    {
        if( imgPlot ) 
        {
            times[0] = ion::get_time();
            image_palette_plot(imgPlot, font);
            times[1] = ion::get_time();
            kittyPlot.Map(imgPlot, KITTY_PNG);
            times[2] = ion::get_time();
            kittyPlot.Display(x,y);
            times[3] = ion::get_time();
            term.move(x2,y2);

            for( int n=3; n > 0; n-- )
                times[n] = (times[n] - times[n-1]) * 1000;

            times[4] = times[1] + times[2] + times[3];

            if( iterations == 20 ) {
                for( int n=0; n < 4; n++ )
                    rates[n] = times[n+1];
            }
            else if( iterations > 20 ) {
                for( int n=0; n < 4; n++ )
                    rates[n] = rates[n] * 0.99 + times[n+1] * 0.01;

                LogVerbose("Plot: %0.3lf (~%0.3lf)  Encode: %0.3lf (~%0.3lf)  Display: %0.4lf (~%0.4lf)  Total: %0.3lf (~%0.3lf)",
                           times[1], rates[0], times[2], rates[1], times[3], rates[2], times[4], rates[3]);
            }

            iterations++;
        }

        const int res = term.pollEvents(100);

        if( res == KITTY_EXIT )
            break;
    }

    SAFE_DELETE(imgPlot);
    SAFE_DELETE(font);
    
    return 0;
}

