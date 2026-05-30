/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/logging.h>
#include <ion/filesystem.h>
#include <ion/cpu_info.h>

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
#include <poll.h>


namespace ion::kitty
{

KittyTerminal* KittyTerminal::instance = NULL; // global instance


// constructor
KittyTerminal::KittyTerminal(bool init_) : eventStream(4096), eventStatus(KITTY_INIT) 
{
	termRaw = new termios();
	termOrg = new termios();

	if( init_ )
		init();
}

// destructor
KittyTerminal::~KittyTerminal()
{
	if( instance == this ) {
		instance = NULL; 
		restore(); 
	}

	SAFE_DELETE(termRaw);
	SAFE_DELETE(termOrg);
}

// init
bool KittyTerminal::init()
{
	// confirm capabilities
	if( !verify() ) {
		LogError("Failed to initialize interactive terminal session (unsupported configuration)");
		return false;
	}

	// direct logs to file
	if( Log::GetFile() == stdout )
		Log::SetFile(("./" + basename(process_path()) + ".log").c_str());

	// log system info
	cpu_print_info();

	// enable UTF-8
	setlocale(LC_ALL, "");
	setlocale(LC_CTYPE, "");

	// enable raw I/O
	cfmakeraw(termRaw);
	tcgetattr(0, termOrg);
	tcsetattr(0, TCSANOW, termRaw);

	// increase stream capacity
	setOutputStream(16384);

	// get window dims
	struct winsize dims;
    ioctl(0, TIOCGWINSZ, &dims);

	cells = int2(dims.ws_col, dims.ws_row);
	pixels = int2(dims.ws_xpixel, dims.ws_ypixel);
	dpi = int2(pixels.x / cells.x, pixels.y / cells.y);

	LogInfo("Terminal:  pixels=%ix%i  cells=%ix%i  dpi=%ix%i  (%s)", 
			pixels.x, pixels.y, cells.x, cells.y, dpi.x, dpi.y, getenv("TERM"));

	// alternate settings
	setAlternateMode(true);
	showCursor(false);

	// enable mouse: 1000 basic, 1006 SGR, 1016 SGR-Pixels
    // ordering: enable application-specific modes. Use DECSET (CSI ? Pm h)
    write("\x1b[?1000h"); // send mouse on button press/release
    write("\x1b[?1006h"); // enable SGR mouse mode (extended coordinates, cell)
    write("\x1b[?1016h"); // enable SGR-Pixels mode (Cx/Cy are pixels)

    // optionally enable all-motion (1003) or button-motion (1002) depending needs
    // Write("\x1b[?1002h"); // cell-motion
    // Write("\x1b[?1003h"); // all-motion

	// enable kitty keyboard protocol: CSI > 1 u (comprehensive keyboard handling)
    write("\x1b[>1u");

	// set stdin non-blocking to allow clean exit handling
    //int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    //fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);

	// flag as initialized
	eventStatus = KITTY_OK;
	instance = this;

	return true;
}

// restore
bool KittyTerminal::restore()
{
	// confirm prior init
	if( eventStatus == KITTY_INIT )
		return true;

	// disable mouse modes
    write("\x1b[?1016l");
    write("\x1b[?1006l");
    write("\x1b[?1000l");

	// disable kitty comprehensive keys
    write("\x1b[<u");

	// restore terminal settings
	showCursor(true);
	setAlternateMode(false);
	tcsetattr(0, TCSANOW, termOrg);

	// forward log text
	if( Log::GetFile() != stdout )
	{
		void* log_buffer = NULL;
		const size_t log_size = load_file(Log::GetFilename(), &log_buffer);

		if( log_size > 0 )
			write((char*)log_buffer, log_size);
	}

	eventStatus = KITTY_INIT;
	return true;
}

// verify
bool KittyTerminal::verify()
{
	const char* term = getenv("TERM");

	if( !term ) {
		LogWarning("Unknown terminal environment ($TERM variable not set)");
		return false;
	}

	if( !strstr(term, "kitty") ) {
		LogWarning("Terminal environment is not compatible with Kitty (%s)", term);
		return false;
	}

	return true;
}

// dispatchEvent
int KittyTerminal::dispatchEvent(const KittyEvent& event)
{
	// check for exit keys (ESC and Ctrl+C)
	if( event.key(KEY_ESCAPE) )
		eventStatus = KITTY_EXIT;
	else if( event.key('c') && event.mods & KEY_CTRL )
		eventStatus = KITTY_EXIT;

	// invoke event handlers
	for( auto& handler : eventHandlers ) 
		handler(event);

	return eventStatus;
}

// pollEvents
int KittyTerminal::pollEvents(int timeout)
{
	// flush output before blocking
	flush();

	// read data into buffer
	char* buffer = NULL;
	const ssize_t len = eventStream.read(&buffer, timeout);

	if( eventStatus == KITTY_EXIT )
		return KITTY_EXIT;
	else if( !len )
		return KITTY_TIMEOUT;
	else if( len < 0 )
		return KITTY_ERROR;

	// scan for events
	for( uint n=0; n < len; n++ )
	{
		uint consumed = 0;

		// find next ESC [ < sequence
		if( n + 3 < len && buffer[n] == '\x1b' && buffer[n+1] == '[' && buffer[n+2] == '<' )
			consumed = parse_mouse_sgr(buffer, len, n); 

		// CSI/SS3 keys
		if( !consumed && n + 1 < len )
			consumed = parse_csi_key(buffer, len, n);

		// Kitty CSI-u
		if( !consumed && n + 1 < len && buffer[n] == '\x1b' && buffer[n+1] == '[' )
			consumed = parse_kitty_key(buffer, len, n);

		// Kitty status message
		if( !consumed && n + 8 < len && buffer[n] == '\x1b' && buffer[n+1] == '_' )
			consumed = parse_kitty_msg(buffer, len, n);
		
		// Other escape codes
		if( !consumed )
			consumed = parse_escape_code(buffer, len, n);

		// ASCII UTF-8
		if( !consumed )
			consumed = parse_ascii_key(buffer, len, n);

		if( !consumed )
			continue;

		n += consumed - 1;
		eventStream.consume(consumed);
	}

	// TODO check for image events of the form:
	//   sscanf(data + offset, "_Gi=%d;OK", &iid);

	return eventStatus;
}

// kitty_print_wchar
static void kitty_print_wchar(const wchar_t* w, int n, int m)
{
    char str[4096];
    int len = 0;

    for( int i=0; i < n; i++ )
    {
        str[len++] = '{';

        for( int j=0; j < m; j++ )
        {
            char c[4];
            const int size = wcrtomb(c, w[i*m+j], NULL);

            str[len++] = '"';

            for( int k=0; k < size; k++ )
                len += snprintf(str + len, sizeof(str) - len, "\\x%hhx", c[k]);

            str[len++] = '"';

            if( j < m-1 ) {
                str[len++] = ',';
                str[len++] = ' ';
            }
        }

        str[len++] = '}';
        str[len++] = ',';
        str[len++] = '\n';   
    }

    str[len++] = '\0';

    LogInfo("wchar_t -> multi-byte sequence:\n\n%s\n", str);
}

#if 0
/*void DrawRect(int x, int y, int width, int height,
				uint8_t foreground=COLOR_DEFAULT,
				uint8_t background=COLOR_DEFAULT,
				uint8_t style=STYLE_DEFAULT);*/

void KittyTerminal::DrawRect(int x, int y, int width, int height,
                             uint8_t fg, uint8_t bg, uint8_t s)
{
    /*constexpr wchar_t wstyles[][8] = {
		{ L'┏', L'━', L'┓', L'┃', L'┛', L'━', L'┗', L'┃' },
		{ L'┌', L'─', L'┐', L'│', L'┘', L'─', L'└', L'│' },
		{ L'▛', L'▀', L'▜', L'▐', L'▟', L'▄', L'▙', L'▌' },
		{ L'╭', L'─', L'╮', L'│', L'┘', L'─', L'╰', L'│' },
	};*/

    constexpr const char* styles[][8] = {
        {"\xe2\x94\x8f", "\xe2\x94\x81", "\xe2\x94\x93", "\xe2\x94\x83", "\xe2\x94\x9b", "\xe2\x94\x81", "\xe2\x94\x97", "\xe2\x94\x83"},
        {"\xe2\x94\x8c", "\xe2\x94\x80", "\xe2\x94\x90", "\xe2\x94\x82", "\xe2\x94\x98", "\xe2\x94\x80", "\xe2\x94\x94", "\xe2\x94\x82"},
        {"\xe2\x96\x9b", "\xe2\x96\x80", "\xe2\x96\x9c", "\xe2\x96\x90", "\xe2\x96\x9f", "\xe2\x96\x84", "\xe2\x96\x99", "\xe2\x96\x8c"},
        {"\xe2\x95\xad", "\xe2\x94\x80", "\xe2\x95\xae", "\xe2\x94\x82", "\xe2\x94\x98", "\xe2\x94\x80", "\xe2\x95\xb0", "\xe2\x94\x82"},
    };

    //kitty_print_wchar((wchar_t*)wstyles, 4, 8);
    constexpr int wz = 3;
    const bool colors = SetColors(fg, bg);

	// header
    SetPosition(x,y);
    
    puts(styles[s][0], wz);
	puts(styles[s][1], wz, width - 2);
	puts(styles[s][2], wz);

	// rows
	for( int r=1; r < height-1; r++ )
	{
        SetPosition(x, y + r);
        puts(styles[s][7], wz);
		put(' ', width - 2);
		puts(styles[s][3], wz);
	}

	// footer
    SetPosition(x, y + height - 1);

    puts(styles[s][6], wz);
	puts(styles[s][5], wz, width - 2);
	puts(styles[s][4], wz);
	
	if( colors )
		ResetColors();
}
#endif

} // namespace ion
