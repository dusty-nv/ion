"""
Colorspace conversion functions between RGB, HSL, hex, ect.
"""
from .dict import NamedDict

COLORSPACES = ['rgb', 'hsv', 'hsl', 'hex']


def rgb(*rgb, to='hex') -> str | tuple:
    """
    Convert RGB to hex, HSL, or HSV.

    r, g, b: integers in [0, 255]

    returns: 'hex' -> '#rrggbb' 
             'hsl' -> (h, s, l)
             'hsv' -> (h, s, v)
    """
    r,g,b,to = unpack(*rgb, to=to, out='rgb')

    if to == 'rgb':
        return (r,g,b)
    elif to == 'hex':
        return rgb_to_hex(r,g,b)
    elif to == 'hsl':
        return rgb_to_hsl(r,g,b)
    elif to == 'hsv':
        return rgb_to_hsv(r,g,b)
    else:
        raise ValueError(f"Colorspace to={to} but should be one of {COLORSPACES}")


def hsl(*hsl, to='hex') -> str | tuple:
    """
    Convert HSL to RGB, HSV or hex.

    h: hue in degrees [0, 360)
    s: saturation [0, 1]
    l: lightness [0, 1]

    returns: 'hex' -> '#rrggbb'
             'rgb' -> (r, g, b)
             'hsv' -> (h, s, v)
    """
    h,s,l,to = unpack(*hsl, to=to, out='hsl')
    
    if to == 'hex':
        return rgb_to_hex(*hsl_to_rgb(h,s,l))
    elif to == 'rgb':
        return hsl_to_rgb(h,s,l)
    elif to == 'hsv':
        return hsl_to_hsv(h,s,l)
    elif to == 'hsl':
        return (h,s,l)
    else:
        raise ValueError(f"Colorspace to={to} but should be one of {COLORSPACES}")


def hsv(*hsv, to='hex') -> str | tuple:
    """
    Convert HSV to RGB, HSL or hex.

    h: hue in degrees [0, 360)
    s: saturation [0, 1]
    v: value [0, 1]

    returns: 'hex' -> '#rrggbb'
             'rgb' -> (r, g, b)
             'hsl' -> (h, s, l)
    """
    h,s,v,to = unpack(*hsv, to=to, out='hsv')
    
    if to == 'hex':
        return rgb_to_hex(*hsv_to_rgb(h,s,v))
    elif to == 'rgb':
        return hsv_to_rgb(h,s,v)
    elif to == 'hsl':
        return hsv_to_hsl(h,s,v)
    elif to == 'hsv':
        return (h,s,v)
    else:
        raise ValueError(f"Colorspace to={to} but should be one of {COLORSPACES}")


################################
## HSV colorspace
################################
def hsv_to_rgb(h, s, v):
    """
    Convert HSV to RGB.
    h: hue in degrees [0, 360)
    s: saturation [0, 1]
    v: value [0, 1]
    returns: (r, g, b) each in [0, 255]
    """
    h = h % 360
    c = v * s
    x = c * (1 - abs((h / 60) % 2 - 1))
    m = v - c

    if 0 <= h < 60:
        rp, gp, bp = c, x, 0
    elif 60 <= h < 120:
        rp, gp, bp = x, c, 0
    elif 120 <= h < 180:
        rp, gp, bp = 0, c, x
    elif 180 <= h < 240:
        rp, gp, bp = 0, x, c
    elif 240 <= h < 300:
        rp, gp, bp = x, 0, c
    else:
        rp, gp, bp = c, 0, x

    r = round((rp + m) * 255)
    g = round((gp + m) * 255)
    b = round((bp + m) * 255)
    return (r, g, b)


def hsv_to_hsl(h, s, v):
    """
    Convert HSV to HSL.
    h: hue in degrees
    s: HSL saturation [0, 1]
    v: value [0, 1]
    returns: (h, s, l)
    """
    l = v * (1 - s / 2)

    if l == 0 or l == 1:
        sl = 0
    else:
        sl = (v - l) / min(l, 1 - l)

    return (h, sl, l)


################################
## HSL colorspace
################################
def hsl_to_rgb(h, s, l) -> tuple:
    """
    Convert HSL to RGB.
    h: hue in degrees [0, 360)
    s: saturation [0, 1]
    l: lightness [0, 1]
    returns: (r, g, b) each in [0, 255]
    """
    h = h % 360
    s = max(0.0, min(1.0, s))
    l = max(0.0, min(1.0, l))

    c = (1 - abs(2 * l - 1)) * s
    x = c * (1 - abs((h / 60) % 2 - 1))
    m = l - c / 2

    if h < 60:
        r1, g1, b1 = c, x, 0
    elif h < 120:
        r1, g1, b1 = x, c, 0
    elif h < 180:
        r1, g1, b1 = 0, c, x
    elif h < 240:
        r1, g1, b1 = 0, x, c
    elif h < 300:
        r1, g1, b1 = x, 0, c
    else:
        r1, g1, b1 = c, 0, x

    r = round((r1 + m) * 255)
    g = round((g1 + m) * 255)
    b = round((b1 + m) * 255)

    return (r, g, b)


def hsl_to_hsv(h, s, l):
    """
    Convert HSL to HSV.
    h: hue in degrees
    s: HSL saturation [0, 1]
    l: lightness [0, 1]
    returns: (h, s_v, v)
    """
    v = l + s * min(l, 1 - l)

    if v == 0:
        sv = 0
    else:
        sv = 2 * (1 - l / v)

    return (h, sv, v)


################################
## RGB colorspace
################################
def rgb_to_hsv(r, g, b):
    """
    Convert RGB to HSV.
    r, g, b: [0, 255]
    returns: (h, s, v)
    """
    r /= 255
    g /= 255
    b /= 255

    mx = max(r, g, b)
    mn = min(r, g, b)
    diff = mx - mn

    v = mx

    if diff == 0:
        h = 0
    elif mx == r:
        h = (60 * ((g - b) / diff) + 360) % 360
    elif mx == g:
        h = (60 * ((b - r) / diff) + 120) % 360
    else:
        h = (60 * ((r - g) / diff) + 240) % 360

    s = 0 if mx == 0 else diff / mx
    return (h, s, v)


def rgb_to_hsl(r, g, b) -> tuple:
    """
    Convert RGB to HSL.
    r, g, b: [0, 255]
    returns: (h, s, l)
    """
    r = max(0, min(255, int(r))) / 255.0
    g = max(0, min(255, int(g))) / 255.0
    b = max(0, min(255, int(b))) / 255.0

    mx = max(r, g, b)
    mn = min(r, g, b)
    d = mx - mn

    # Lightness
    l = (mx + mn) / 2

    # Saturation
    if d == 0:
        h = 0
        s = 0
    else:
        s = d / (1 - abs(2 * l - 1))

        if mx == r:
            h = 60 * (((g - b) / d) % 6)
        elif mx == g:
            h = 60 * (((b - r) / d) + 2)
        else:
            h = 60 * (((r - g) / d) + 4)

    return (round(h), round(s, 4), round(l, 4))


def rgb_to_hex(r, g, b) -> str:
    """Convert RGB into hex '#rrggbb' string."""
    return f"#{int(r):02x}{int(g):02x}{int(b):02x}"


def hex_to_rgb(hex: str, to='rgb') -> tuple:
    """
    Convert "#rrggbb" or "rrggbb" to (r,g,b)
    or HSV/HSL depending on output format.
    """
    hex = hex.strip().lstrip("#")

    if len(hex) != 6:
        raise ValueError("Expected a 6-digit hex color")

    r = int(hex[0:2], 16)
    g = int(hex[2:4], 16)
    b = int(hex[4:6], 16)

    if to == 'rgb':
        return (r, g, b)
    else:
        return rgb(r, g, b, to=to)


def unpack(*color, to=None, out='rgb') -> tuple:
    """Unpacks a color tuple or string."""
    if isinstance(to, str):
        to = to.lower()
    if len(color) == 1:
        color = color[0]
    elif len(color) == 2:
        if isinstance(color[0], (tuple,list,set)) and \
            isinstance(color[1], str):
            to = color[1]
            color = color[0]
            
    if isinstance(color, str):
        return *rgb(hex_to_rgb(color), to=out), to
    elif len(color) == 4:
        if isinstance(color[3], str):
            return *color[:3], color[3].lower()
    elif len(color) == 3:
        return *color, to

    raise ValueError(f"Invalid {to} color specified:  {color}")


################################
## Shades, tones, and tints
################################
def tint(color, tint, to='hex'):
    """
    Return the shade of a HSL or hex color that was 
    lightened or darkened a color by a tint factor.
    Tints < 1.0 will darken the color by X%, while
    tints > 1.0 will lighten it (up to 100% lightness)
    """
    h,s,l = hsl(color, to='hsl')
    return hsl(h, s, l * tint, to=to)


def palette(h, s, l, output='hex') -> dict:
    """
    Generates a color palette from HSL base color and returns a dict of 
    related colors from the color wheel (e.g. complimentary, analogous, ect.)
    """
    h,s,l = hsl(h,s,l,'hsl')

    pal = NamedDict(
        base = hsl(h, s, l, output),                # Primary base
        comp = hsl(h + 180, s, l, output),          # Complement: +180°
        triadic_1 = hsl(h + 120, s, l, output),     # Triadic 1: +120°
        triadic_2 = hsl(h + 240, s, l, output),     # Triadic 2: +240°
        analog_1 = hsl(h + 30, s, l, output),       # Analogous 1: +30
        analog_2 = hsl(h - 30, s, l, output),       # Analogous 2: -30°
        split_comp_1 = hsl(h + 150, s, l, output),  # Split Comp 1: +150°
        split_comp_2 = hsl(h + 210, s, l, output),  # Split Comp 2: +210°
        tetradic_1 = hsl(h + 90, s, l, output),     # Tetradic 1: +90°
        tetradic_2 = hsl(h + 270, s, l, output),    # Tetradic 2: +270°
        lighter = hsl(h + 1, s, l * 1.2, output),   # +1° hue shift, lightness +20%
        darker = hsl(h, s, l * 0.8, output),        # No hue shift, lightness -20%
    )

    for i in range(5,101,5):
        pal[f'lighter_{i}'] = hsl(h, s, l * 1.0 + float(i) / 100)

    for i in range(5,101,5):
        pal[f'darker_{i}'] = hsl(h, s, l * 1.0 - float(i) / 100)

    return pal
