/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/argparse.h>


using namespace ion::kitty;
using std::string;


int main(int argc, char * argv[]) 
{
    auto parser = argparse::ArgumentParser().description("Kitty Graphics Protocol for rendering images in terminal");

    parser.add_argument("--load").help("Load image from file");

    parser.add_argument("-W", "--width").type<int>().def(0).help("Resize the image to this width (in pixels)");
    parser.add_argument("-H", "--height").type<int>().def(0).help("Resize the image to this height (in pixels)");
    parser.add_argument("-x").type<int>().def(0).help("X coordinate to display the image at");
    parser.add_argument("-y").type<int>().def(0).help("Y coordinate to display the image at");
    
    parser.add_logging();

    auto args = parser.parse_args(argc, argv);
    const string img_path = args.get_value("load");

    if( img_path.empty() )
        return 0;

    KittyTerminal term(true);
    KittyImage img;

    term.Clear();

    if( !img.Load(img_path, args.get_value<int>("width"), args.get_value<int>("height")) )
        return 1;

    int x = args.get_value<int>("x");
    int y = args.get_value<int>("y");

    img.Display(x, y);

    //ion::sleep(2.0);

#if 0
    for( int n=1; n < 10; n++ ) {
        term.SetPosition(n, n);
        printf("HELLO!");
        fflush(stdout);
        ion::sleep(0.5);
    }
#endif

    while(true)
    {
        const int res = term.PollEvents(1000);

        if( res == KITTY_EXIT )
            break;
    }

    return 0;
}

