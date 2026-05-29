/*
 * Copyright (c) 2026, GAMMA RAY LABS. All rights reserved.
 */
#include <ion/kitty.h>
#include <ion/logging.h>


namespace ion::kitty
{

// convert CSI to KeyCode enum
static inline uint8_t kitty_key_csi(const char c) {
    switch(c) {
        case 'A': return KEY_UP;
        case 'B': return KEY_DOWN;
        case 'C': return KEY_RIGHT;
        case 'D': return KEY_LEFT;
        case 'P': return KEY_F1;
        case 'Q': return KEY_F2;
        case 'R': return KEY_F3;
        case 'S': return KEY_F4;
        default:  return 0;
    }
}

// convert escape sequences to KeyCode enum
static inline uint8_t kitty_key_ctrl(const char c) {
    switch(c) {
        case '\r': return KEY_ENTER;
        case '\n': return KEY_ENTER;
        case '\t': return KEY_TAB;
        case 0x08: return KEY_BACKSPACE;
        default:   return 0;
    }
}

// convert mouse scrolling codes to EventType enum
static inline uint8_t kitty_wheel_code( const uint code )
{
    switch(code) {
        case 64:    return KITTY_WHEEL_UP;
        case 65:    return KITTY_WHEEL_DOWN;
        case 66:    return KITTY_WHEEL_LEFT;
        case 67:    return KITTY_WHEEL_RIGHT;
        default:    return 0;
    }
}

// parse number from stream and advance pointer
static inline uint parse_uint_ptr(const char **p, const char *end) 
{
    uint v = 0;
    
	while( *p < end && **p >= '0' && **p <= '9' ) 
		v = v * 10 + (uint)(*(*p)++ - '0');

    return v;
}

//-----------------------------------------------------------------------------
// KITTY status message parsing of the form:
//      <ESC>_Gi=<id>;OK<ESC>\
//      <ESC>_Gi=<id>,p=<id>;OK<ESC>\
//      <ESC>_Gi=<id>;ENOENT:<some detailed error msg><ESC>\
//-----------------------------------------------------------------------------
size_t KittyTerminal::parse_kitty_msg(const char* buf, size_t len, size_t pos) 
{
    if( pos + 8 >= len ) 
		return 0;

    // sequence begins with <ESC>_G
    if( buf[pos] != '\x1b' || buf[pos+1] != '_' || buf[pos+2] != 'G' ) 
		return 0;

    buf += pos + 1;
    len -= pos + 1;

    int iid = 0;
    int pid = -1;
    int chr = 0;

    // check if placement is included (p=N)
    if( memmem(buf, len, "p=", 2) != NULL ) {
        if( sscanf(buf, "_Gi=%d,p=%d;%n", &iid, &pid, &chr) != 2 )
            return 0;
    }
    else {
        if( sscanf(buf, "_Gi=%d;%n", &iid, &chr) != 1 )
            return 0;
    }

    if( chr + 2 >= len )
        return 0;

    buf += chr;
    len -= chr;

    // look for the end sequence: <ESC><BS> 
    char* end = (char*)memmem(buf, len, "\x1b\\", 2);

    if( !end )
        return 0;

    *end = '\0';
    chr += end - buf + 2;

    // log errors / status messages
    if( strncmp(buf, "OK", 2) != 0 ) {
        LogWarning("Kitty image status - %s (i=%i p=%i)", buf, iid, pid);
    }
    /*else {
        LogVerbose("Kitty image status - %s (i=%i p=%i)", buf, iid, pid);
    }*/

    return chr + 1; // include leading <ESC>
}

//-----------------------------------------------------------------------------
// KITTY Keyboard CSI u parsing
//
// The primary forms:
//   CSI # ; modifiers u           (where # is key number)
//   CSI u                         (text as UTF-8 with progressive enhancement; 
//                                  handled below as CSI <u with codepoints)
// This implementation handles:
//   - CSI <number> ; <mods> u
//   - CSI u with embedded codepoints separated by semicolons: ESC [ < ... u
//
// We look for ESC '[' ... 'u' sequences and attempt to parse fields.
// We parse generic digits - kitty encodes text as code points after qualifiers
//-----------------------------------------------------------------------------
size_t KittyTerminal::parse_kitty_key(const char *buf, size_t len, size_t pos) 
{
    if( pos + 2 >= len ) 
		return 0;

    if( buf[pos] != '\x1b' || buf[pos+1] != '[' ) 
		return 0;

    const char *p = buf + pos + 2;
    const char *end = buf + len;

    // scan until 'u' or exhausted
    const char *upos = NULL;

    for( const char *q = p; q < end; ++q ) {
		// stop early if hits other terminator that isn't part of this protocol (like '~' etc)
        if (*q == 'u') { 
			upos = q; 
			break; 
		}
    }

    if( !upos ) 
		return 0; // incomplete

    // copy small slice to mutable parse (avoid allocations by parsing in place via pointers)
    const char *q = p;

    // If starts with digits or '1' etc -> parse number; else if immediate 'u' maybe textless; handle generic fields
    // Simple strategy: read first number (key), then optional ; modifiers, then maybe ; text-codepoints ...
    if( q >= upos ) {
        // treat as simple CSI u (no payload)
        //printf("KITTY: CSI u (empty)\n");
        return (size_t)(upos - (buf + pos) + 1);
    }
    
	if( *q < '0' || *q > '9' ) {
        // Not starting with digit -> not kitty key sequence we handle
        //printf("KITTY: unrecognized key %c\n", *q);
        return 0;
    }
    
	uint keynum = parse_uint_ptr(&q, upos);
    uint mods = 0;
    
	// optional ;mods 
    if( q < upos && *q == ';' ) {
        q++;
        if( q < upos && *q >= '0' && *q <= '9' ) 
			mods = parse_uint_ptr(&q, upos);
    }
    
	// At this point kitty can include additional semicolon-separated codepoints representing text.
    // We'll collect remaining numeric fields (if any) until 'u' as code points

    /*unsigned codepoints[16];
    size_t cp_count = 0;
    while (q < upos && *q == ';' && cp_count < 16) {
        q++;
        if (q < upos && *q >= '0' && *q <= '9') {
            codepoints[cp_count++] = parse_uint_ptr(&q, upos);
        } else {
            break;
        }
    }*/

    /* event type is encoded in modifiers top bits per spec:
       low bits of modifiers are: bit0 shift, bit1 alt, bit2 ctrl, plus other flags (we print raw mods).
       The spec encodes the event type (press/release/repeat) in a separate mechanism: for CSI key;mods;0u ? 
       Simpler: many terminals encode release as modifiers having high bit set (progressive flags). 
       For brevity we treat all as PRESS unless mods includes 0x200 (bit 9) which kitty uses for release? 
       To be robust print raw mods and codepoints. */

    dispatchEvent(KittyEvent(KITTY_KEY, keynum, mods > 0 ? mods - 1 : 0));

    //printf("KITTY: key=%u mods=%u", keynum, mods);

    /*if (cp_count) {
        printf(" text_cp=[");
        for (size_t i=0;i<cp_count;i++) {
            if (i) printf(",");
            printf("%u", codepoints[i]);
        }
        printf("]");
    }
    printf("\n");*/

    return (size_t)(upos - (buf + pos) + 1);
}

// CSI/SS3 parser: arrows, parameterized arrows, and tilde keys (with modifiers)
size_t KittyTerminal::parse_csi_key(const char *buf, size_t len, size_t pos) {
    if (pos + 1 >= len) return 0;

    // SS3: ESC 'O' <final>
    if (buf[pos] == '\x1b' && buf[pos+1] == 'O') {
        if( pos + 2 >= len ) 
            return 0;

        const uint8_t key = kitty_key_csi(buf[pos+2]);

        if( key != 0 ) {
            dispatchEvent(KittyEvent(KITTY_KEY, key, 0));
            return 3;
        }

        return 0;
    }

    #define declare_mods(var)      \
        unsigned var = 0, mods=0;  \
        const char* q = params;    \
        const char* pend = params + params_len; 

    #define decode_mods(var)                          \
        while (q < pend && *q >= '0' && *q <= '9') {  \
            var = var*10 + (unsigned)(*q - '0');      \
            ++q;                                      \
        }

    #define shift_mods(val)  (val > 0 ? val - 1 : 0)

    // CSI: ESC '[' ... final in 0x40..0x7E
    if( buf[pos] == '\x1b' && buf[pos+1] == '[' ) {
        size_t i = pos + 2;
        if(i >= len) return 0;
        
        // find final byte
        while( i < len ) {
            unsigned char b = buf[i];
            if( b >= 0x40 && b <= 0x7E ) {
                char final = (char)b;
                size_t payload_len = i - (pos + 2);
                const char *params = buf + pos + 2;
                size_t params_len = payload_len;

                // Simple arrow: ESC [ A/B/C/D (no params)
                if((final >= 'A' && final <= 'D') && params_len == 0) {
                    dispatchEvent(KittyEvent(KITTY_KEY, kitty_key_csi(final), 0));
                    return i - pos + 1;
                }

                // Parameterized arrow: ESC [ 1 ; <mods> A/B/C/D
                if((final >= 'A' && final <= 'D') && params_len >= 3) {
                    declare_mods(v1)
                    decode_mods(v1)
                    if( q < pend && *q == ';' ) {
                        ++q;
                        decode_mods(mods)
                        if (q == pend) {
                            dispatchEvent(KittyEvent(KITTY_KEY, kitty_key_csi(final), shift_mods(mods)));
                            return i - pos + 1;
                        }
                    }
                }

                // Parameterized F1..F4: ESC [ 1 ; <mods> P/Q/R/S  -> F1..F4
                if((final >= 'P' && final <= 'S') && params_len >= 3) {
                    declare_mods(v1)
                    decode_mods(v1)
                    if (q < pend && *q == ';') {
                        ++q;
                        decode_mods(mods)
                        if(q == pend && v1 == 1) {
                            dispatchEvent(KittyEvent(KITTY_KEY, kitty_key_csi(final), shift_mods(mods)));
                            return i - pos + 1;
                        }
                    }
                }

                // Tilde family: ESC [ <n> ~  optionally ESC [ <n> ; <mods> ~
                if(final == '~' && params_len >= 1) {
                    declare_mods(nval)
                    decode_mods(nval)
                    if(q == pend) {
                        dispatchEvent(KittyEvent(KITTY_KEY, nval, 0));
                        return i - pos + 1;
                    }
                    // maybe semicolon mods: ;mods
                    if(q < pend && *q == ';') {
                        ++q;
                        decode_mods(mods)
                        if(q == pend) {
                            dispatchEvent(KittyEvent(KITTY_KEY, nval, shift_mods(mods)));
                            return i - pos + 1;
                        }
                    }
                }
                return 0; // other CSI sequences
            }
            ++i;
        }
        return 0; // incomplete
    }
    return 0;
}

// parse ASCII keys
size_t KittyTerminal::parse_ascii_key(const char *buf, size_t len, size_t pos) 
{
    unsigned char c = (unsigned char)buf[pos];
    
    // printable ASCII (space..~) excluding ESC and DEL
    if( c >= 0x20 && c != 0x1b && c != 0x7f ) {
        // UTF-8 decode based on leading byte
        size_t need = 1;

        if ((c & 0x80) == 0x00) need = 1;
        else if ((c & 0xE0) == 0xC0) need = 2;
        else if ((c & 0xF0) == 0xE0) need = 3;
        else if ((c & 0xF8) == 0xF0) need = 4;
        else return 0; // invalid leading byte (consume 1?)
        
        if(pos + need > len) 
            return 0; // incomplete

        // validate continuation bytes
        unsigned cp = 0;
        if(need == 1) cp = c;
        else {
            cp = c & ((1 << (8 - need)) - 1);
            bool ok = true;
            for(size_t i = 1; i < need; ++i) {
                const unsigned char cc = (unsigned char)buf[pos + i];
                if ((cc & 0xC0) != 0x80) { ok = false; break; }
                cp = (cp << 6) | (cc & 0x3F);
            }
            if(!ok)
                return 0; // invalid sequence (consume 1?)
        }
        
        // print the raw UTF-8 bytes and codepoint
        if( cp < 256 )
            dispatchEvent(KittyEvent(KITTY_KEY, cp, 0));

        return need;
    }

    /* handle control chars (newline, tab, backspace) if desired */
    const uint8_t ctrl_code = kitty_key_ctrl(c);

    if( ctrl_code != 0 ) {
        dispatchEvent(KittyEvent(KITTY_KEY, ctrl_code, 0));
        return 1;
    }

    return 0;
}

// parse unrecognized escape codes
size_t KittyTerminal::parse_escape_code(const char* buf, size_t len, size_t pos)
{
    // 7-bit C1 sequences: bytes in range of 0x80..0x9F
    // (single control bytes equal to ESC plus a byte in 0x40..0x5F)
    if( buf[pos] >= 0x80 && buf[pos] <= 0x9F )
        return 1;

    // Otherwise check sequence begins with ESC (len >= 3)
    if( buf[pos] != '\x1b' || pos + 2 >= len ) 
        return 0;

    const char cmd = buf[pos+1];

    if( cmd == ']') 
    {
        // OSC (Operating System Command) terminated by BEL (0x07) OR by the  
        // String Terminator sequence (ESC followed by backslash, i.e. 0x1B 0x5C)
        for( size_t n=pos+2; n < len; n++ ) {
            if( buf[n] == 0x07 )
                return (n - pos) + 1;

            if( n < len - 1 && buf[n] == '\x1b' && buf[n+1] == '\\' )
                return (n - pos) + 2;
        }
    }
    else if( cmd == '[' ) 
    {
        // CSI ends at the first byte in the range 0x40..0x7E
        // Parameters are bytes 0x30..0x3F and 0x20..0x2F
        for( size_t n=pos+2; n < len; n++ ) {
            if( buf[n] >= 0x40 && buf[n] <= 0x7E )
                return (n - pos) + 1;
        }
    }
    else if( cmd == 'P' || cmd == '^' || cmd == '_' )
    {
        // 'P' (DCS) '^' (PM) '_' (APC) — device-control strings
        // also terminated by the String Terminator sequence 
        for( size_t n=pos+2; n < len-1; n++ ) {
            if( buf[n] == '\x1b' && buf[n+1] == '\\' )
                return (n - pos) + 2;
        }
    }

    return 0;
}

// SGR mouse event parsing
size_t KittyTerminal::parse_mouse_sgr(const char *buf, size_t len, size_t pos) {

    if (pos + 3 >= len) return 0;
    if (buf[pos] != '\x1b' || buf[pos+1] != '[' || buf[pos+2] != '<') return 0;
    const char *p = buf + pos + 3;
    const char *end = buf + len;
    if (p >= end || *p < '0' || *p > '9') return 0;
    unsigned cb = parse_uint_ptr(&p, end);
    if (p >= end || *p != ';') return 0; p++;
    if (p >= end || *p < '0' || *p > '9') return 0;
    unsigned cx = parse_uint_ptr(&p, end);
    if (p >= end || *p != ';') return 0; p++;
    if (p >= end || *p < '0' || *p > '9') return 0;
    unsigned cy = parse_uint_ptr(&p, end);
    if (p >= end) return 0;
    char term = *p++;
    if (term != 'M' && term != 'm') return 0;
    bool release = (term == 'm');
    if (cx > 0) cx -= 1;
    if (cy > 0) cy -= 1;
    if (cb >= 64 && cb <= 67) {
        dispatchEvent(KittyEvent(kitty_wheel_code(cb), cx, cy, 1));
    } else {
        dispatchEvent(KittyEvent(
            (cb & 0x8) ? KITTY_MOUSE_MOVE : release ? KITTY_MOUSE_UP : KITTY_MOUSE_DOWN,
            (cb & 0x3), cx, cy
        ));
    }

    return (size_t)(p - (buf + pos));
}

} // namespace ion
