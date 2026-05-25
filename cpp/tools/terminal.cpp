/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/argparse.h>
#include <ion/filesystem.h>


using namespace ion::kitty;


void onEvent(const KittyEvent& event)
{
    event.print();
}


int main(int argc, char * argv[]) 
{
    auto parser = argparse::ArgumentParser().description("Kitty Graphics Protocol for rendering images in terminal");

    parser.add_argument("--load").help("Load image from file");

    parser.add_argument("-W", "--width").type<int>().def(0).help("Resize the image to this width (in pixels)");
    parser.add_argument("-H", "--height").type<int>().def(0).help("Resize the image to this height (in pixels)");
    parser.add_argument("-x").type<int>().def(2).help("X coordinate to display the image at");
    parser.add_argument("-y").type<int>().def(2).help("Y coordinate to display the image at");
    
    parser.add_logging();

    auto args = parser.parse_args(argc, argv);

    // setup terminal
    KittyTerminal term(true);

    term.addEventHandler(onEvent);
    //term.addEventHandler(std::bind_front(&MyStruct::onEvent, &s));

    //term.DrawRect(20, term.GetRows() - 10, 10, 10, BLUE);
    //term.DrawRect(32, term.GetRows() - 10, 15, 10, LIGHT_GREEN, GREEN, STYLE_ROUND);

    // load/display image
    if( args.get("load") )
    {
        KittyImage img;

        if( !img.Load(args.get_value("load"), args.get_value<int>("width"), args.get_value<int>("height")) )
            return 1;

        const int2 cells = term.cell(img.width, img.height);

        int x = args.get_value<int>("x");
        int y = args.get_value<int>("y");

        img.Display(x, y);

        y += cells.y + 1;

        term.print(x, y++, "%s (%ux%u px)", ion::basename(args.get_value("load")).c_str(), img.width, img.height);
        term.move(0,++y);
        term.flush();
    }

    // poll for events
    while(true)
    {
        const int res = term.pollEvents(1000);

        if( res == KITTY_EXIT )
            break;
    }

    return 0;
}

