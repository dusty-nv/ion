/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/logging.h>
#include <ion/filesystem.h>

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
#include <poll.h>


namespace ion::kitty
{

KittyTerminal* KittyTerminal::instance = NULL; // global instance


// Constructor
KittyTerminal::KittyTerminal( bool init ) : rows(0), cols(0), width(0), height(0), status(KITTY_OK)
{
	termRaw = new termios();
	termOrg = new termios();

	if( init )
		Init();
}

// Destructor
KittyTerminal::~KittyTerminal()
{
	if( instance == this ) {
		instance = NULL; 
		Restore(); 
	}

	SAFE_DELETE(termRaw);
	SAFE_DELETE(termOrg);
}

// Init
bool KittyTerminal::Init()
{
	// confirm capabilities
	if( !VerifyCaps() ) {
		LogError("Failed to initialize interactive terminal session (unsupported configuration)");
		return false;
	}

	// direct logs to file
	if( Log::GetFile() == stdout )
		Log::SetFile(("./" + basename(process_path()) + ".log").c_str());

	// enable UTF-8
	setlocale(LC_ALL, "");
	setlocale(LC_CTYPE, "");

	// enable raw I/O
	cfmakeraw(termRaw);
	tcgetattr(0, termOrg);
	tcsetattr(0, TCSANOW, termRaw);

	// get window dims
	struct winsize dims;
    ioctl(0, TIOCGWINSZ, &dims);

	rows = dims.ws_row;
	cols = dims.ws_col;

	width = dims.ws_xpixel;
	height = dims.ws_ypixel;
	
	LogInfo("Terminal dimensions:  %ux%u px  (%ux%u cells)", width, height, cols, rows);

	// alternate settings
	SetAlternateMode(true);
	ShowCursor(false);

	// enable mouse: 1000 basic, 1006 SGR, 1016 SGR-Pixels
    // ordering: enable application-specific modes. Use DECSET (CSI ? Pm h)
    Write("\x1b[?1000h"); // send mouse on button press/release
    Write("\x1b[?1006h"); // enable SGR mouse mode (extended coordinates, cell)
    Write("\x1b[?1016h"); // enable SGR-Pixels mode (Cx/Cy are pixels)

    // optionally enable all-motion (1003) or button-motion (1002) depending needs
    // Write("\x1b[?1002h"); // cell-motion
    // Write("\x1b[?1003h"); // all-motion

	// enable kitty keyboard protocol: CSI > 1 u (comprehensive keyboard handling)
    Write("\x1b[>1u");

	// set stdin non-blocking to allow clean exit handling
    //int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    //fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);

	instance = this; // set global instance
	return true;
}

// Restore
bool KittyTerminal::Restore()
{
	// disable mouse modes
    Write("\x1b[?1016l");
    Write("\x1b[?1006l");
    Write("\x1b[?1000l");

	// disable kitty comprehensive keys
    Write("\x1b[<u");

	// restore terminal settings
	ShowCursor(true);
	SetAlternateMode(false);
	tcsetattr(0, TCSANOW, termOrg);

	// forward log text
	if( Log::GetFile() != stdout )
	{
		void* log_buffer = NULL;
		const size_t log_size = load_file(Log::GetFilename(), &log_buffer);

		if( log_size > 0 )
			Write((char*)log_buffer, log_size);
	}

	return true;
}

// VerifyCaps
bool KittyTerminal::VerifyCaps()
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

// DispatchEvent
int KittyTerminal::DispatchEvent(const KittyEvent& event)
{
	// check for exit keys (ESC and Ctrl+C)
	if( event.key(KEY_ESCAPE) )
		status = KITTY_EXIT;
	else if( event.key('c') && event.mods & KEY_CTRL )
		status = KITTY_EXIT;

	// invoke event handlers
	for( auto& handler : eventHandlers ) 
		handler(event);

	return status;
}

// PollEvents
int KittyTerminal::PollEvents(int timeout)
{
	// flush output before blocking
	Flush();

	// read data into buffer
	const int n = Read(timeout);

	if( n <= 0 )
		return n;

	// scan for events
	uint pos = inputStart;

	while( pos < inputEnd )
	{
		uint consumed = 0;

		// find next ESC [ < sequence
		if( pos + 3 < inputEnd && inputBuffer[pos] == '\x1b' && inputBuffer[pos+1] == '[' && inputBuffer[pos+2] == '<' )
			consumed = parse_mouse_sgr(inputBuffer, inputEnd, pos); 

		// CSI/SS3 keys
		if( consumed == 0 && pos + 1 < inputEnd )
			consumed = parse_csi_key(inputBuffer, inputEnd, pos);

		// Kitty CSI-u
		if( consumed == 0 && pos + 1 < inputEnd && inputBuffer[pos] == '\x1b' && inputBuffer[pos+1] == '[' )
			consumed = parse_kitty_key(inputBuffer, inputEnd, pos);

		// Other escape codes
		if (consumed == 0 )
			consumed = parse_escape_code(inputBuffer, inputEnd, pos);

		// ASCII UTF-8
		if( consumed == 0 )
			consumed = parse_ascii_key(inputBuffer, inputEnd, pos);

		if( consumed == 0 ) {
			pos++;
			continue;
		}

		pos += consumed;
		inputStart = pos; // we can drop consumed prefix
	}

	// TODO check for image events of the form:
	//   sscanf(data + offset, "_Gi=%d;OK", &iid);

	return status;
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

// DrawRect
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

} // namespace ion
