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
KittyTerminal::KittyTerminal( bool init ) : rows(0), cols(0), width(0), height(0)
{
	inputStatus = KITTY_OK;
	inputStart = 0;
	inputEnd = 0;
	outputLen = 0;

	// clear I/O buffers
	memset(inputBuffer, 0, sizeof(inputBuffer));
	memset(outputBuffer, 0, sizeof(outputBuffer));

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

// ReadInput
int KittyTerminal::readInput(int timeout, char* out, size_t size)
{
	struct pollfd fds[1];
    memset(fds, 0, sizeof(fds));
    fds[0].fd = fileno(stdin);
    fds[0].events = POLLIN;

	const int res = poll(fds, 1, timeout);

    if( res < 0 )
        return KITTY_ERROR;

    if( (fds[0].revents & POLLIN) == 0 )
        return KITTY_TIMEOUT;

    const int rcvd = read(STDIN_FILENO, out, size-1);

	//if( rcvd > 0 )
	//	out[rcvd] = '\0';

	return rcvd;
}

// ReadInput
int KittyTerminal::readInput(int timeout)
{
	// rotate or compact buffer if needed
	if( inputEnd == sizeof(inputBuffer) )
	{
		if( inputStart > 0 ) { 
			memmove(inputBuffer, inputBuffer + inputStart, inputEnd - inputStart); 
			inputEnd -= inputStart; 
			inputStart = 0; 
		}
		else { 
			// buffer full, drop oldest bytes to avoid stall
			inputStart = 0;
			inputEnd = 0;
		}
	}

	// read data into buffer
	const int n = readInput(timeout, inputBuffer + inputEnd, sizeof(inputBuffer) - inputEnd);

	if( n <= 0 )
		return n;
	
	inputEnd += n;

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

	return inputStatus;
}

// DispatchEvent
int KittyTerminal::DispatchEvent(const KittyEvent& event)
{
	// check for exit keys (ESC and Ctrl+C)
	if( event.key(KEY_ESCAPE) )
		inputStatus = KITTY_EXIT;
	else if( event.key('c') && event.mods & KEY_CTRL )
		inputStatus = KITTY_EXIT;

	// invoke event handlers
	for( auto& handler : eventHandlers ) 
		handler(event);

	return inputStatus;
}

// PollEvents
int KittyTerminal::PollEvents(int timeout)
{
#if 1
	// flush output before blocking
	Flush();

	// changed to streaming parser
	return readInput(timeout);
#else
	int iid=-1;
	char data[256];
	size_t offset=0;

	/*
     * loop until we see the image id from kitty acknowledging
     * the image upload. keypresses can arrive on their own,
     * or before or after the image id response from kitty.
     */
	do {
		const int rcvd = Read(timeout, data, sizeof(data));

		if( rcvd < 0 )
			return KITTY_ERROR;
		else if( rcvd == 0 )
			return KITTY_TIMEOUT;

		// look for command escape sequence
		const char* esc = strchr(data, '\x1B');

		if( esc != NULL ) {
			offset = (esc - data) + 1;
			const int res = sscanf(data + offset, "_Gi=%d;OK", &iid);
			if( res != 1 ) offset = 0;
		}

		if( offset == 2 ) {
			// keypress at the beginning of the response
			DispatchEvent(data[0]);
		}
		else if( offset == 1 ) {
			// keypress at the end of the response
			const char* ok = strstr(data + offset, ";OK\x1B\\");
            const size_t ko = (ok != NULL) ? ((ok - data) + 5) : 0;

            if( rcvd > ko )
                DispatchEvent(data[ko]);
		}
		else if( offset == 0 && rcvd == 1 ) {
			// keypress on its own
			DispatchEvent(data[0]);
		}

	} while(iid > 0);

	return KITTY_OK;
#endif
}

} // namespace ion
