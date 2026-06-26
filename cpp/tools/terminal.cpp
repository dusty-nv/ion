/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/kitty_menu.h>
#include <ion/kitty_colors.h>

#include <ion/argparse.h>
#include <ion/filesystem.h>
#include <ion/font.h>
#include <ion/logging.h>


using namespace ion::kitty;
using namespace ion::image;


KittyMenu* menu = NULL;
KittyMenu* animate = NULL;

void createMenu()
{
    menu = new KittyMenu();
    animate = new KittyMenu("Animate", 1, MENU_CHECKBOX, menu);
    menu->AddItem(new KittyMenu("Option 2", 0, MENU_CHECKBOX));
    
    KittyMenu* submenu = new KittyMenu("Drop-down", menu);

    submenu->AddItem(new KittyMenu("Item XYZ"));
    submenu->AddItem(new KittyMenu("Item 2"));

    menu->AddItem(new KittyMenu("Menu 4"));
}

void onEvent(const KittyEvent& event)
{
    event.print(1, kitty_terminal()->rows() - 2);

    if( menu->Event(event) )
        return;
    else if( menu->IsVisible() )
        menu->Hide();
    else if( event.type != KITTY_MOUSE_DOWN && event.button == 2 ) {
        if( !menu->Display(event.x, event.y) )
            LogWarning("Failed to display context menu");
    }
}

inline int calcMetrics( double* times, double* rates, int N )
{
    static uint64_t iterations = 0;

    for( int n=N-1; n > 0; n-- )
        times[n] = (times[n] - times[n-1]) * 1000;

    times[N] = 0;

    for( int n=1; n < N; n++ )
        times[N] += times[n];

    if( iterations == 20 ) {
        for( int n=0; n < N; n++ )
            rates[n] = times[n+1];
    }
    else if( iterations > 20 ) {
        for( int n=0; n < N; n++ )
            rates[n] = rates[n] * 0.99 + times[n+1] * 0.01;
    }

    return ++iterations;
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
    term.addEventHandler(onEvent); // std::bind_front(&MyStruct::onEvent, &s)
    createMenu();

    // layout coordinates
    int x = args.get_value<int>("x");
    int y = args.get_value<int>("y");

    int2 plotPos(x,y), textPos(0,y);

    // load/display image
    if( args.get("load") )
    {
        KittyImage img;

        if( !img.Load(args.get_value("load"), args.get_value<int>("load_width"), args.get_value<int>("load_height")) )
            return 1;

        img.Display(x,y);

        const int2 cells = term.cell(img.width, img.height);
        term.print(x, y + cells.y + 1, "%s (%ux%u px)", ion::basename(args.get_value("load")).c_str(), img.width, img.height);

        plotPos.x += cells.x + 2;
        textPos.y += cells.y + 3;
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

    double rates[] = {0,0,0,0};
    double times[] = {0,0,0,0,0};
    int iterations = 0;

    // poll for events
    while(true)
    {
        if( !animate->IsChecked() )
            goto poll_events;

        if( imgPlot ) 
        {
            times[0] = ion::get_time();
            image_palette_plot(imgPlot, font);
            times[1] = ion::get_time();
            kittyPlot.Map(imgPlot, KITTY_PNG);
            times[2] = ion::get_time();
            kittyPlot.Display(plotPos);
            times[3] = ion::get_time();
            
            if( calcMetrics(times, rates, 4) > 20 ) {
                LogVerbose("Plot: %0.3lf (~%0.3lf)  Encode: %0.3lf (~%0.3lf)  Display: %0.4lf (~%0.4lf)  Total: %0.3lf (~%0.3lf)",
                           times[1], rates[0], times[2], rates[1], times[3], rates[2], times[4], rates[3]);
            }
        }

        term.print(x, y-1, COLOR_RGB("%s", 0, 220, 127), ion::timefmt(ion::timestamp(), ion::YMD_HMMS).c_str());
        term.move(textPos);

    poll_events:
        const int res = term.pollEvents(100);

        if( res == KITTY_EXIT )
            break;
    }

    SAFE_DELETE(imgPlot);
    SAFE_DELETE(font);
    SAFE_DELETE(menu);

    return 0;
}

