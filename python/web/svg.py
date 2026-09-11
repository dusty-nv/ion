"""SVG rendering + manipulation routines."""
import math
import shutil
import subprocess

from pathlib import Path
from typing import Optional

from xml.etree import ElementTree as ET
from ion import unpack_padding, logging 


SVG = "http://www.w3.org/2000/svg"
log = logging.getLogger(__name__)

__all__ = ['svg_convert', 'svg_tag', 'svg_viewbox', 'svg_pad_canvas', 
           'svg_add_layers', 'svg_interpolate_curve']


def svg_tag(name: str) -> str:
    """Construct XML tag in SVG namespace."""
    return f'{{{SVG}}}{name}'


def svg_viewbox(root: str | ET.Element) -> tuple[float, float, float, float]:
    """Extract SVG viewbox dimensions from XML."""
    if isinstance(root, str): 
        root = ET.fromstring(root)

    vb = root.get("viewBox")
    
    if vb is None: 
        raise ValueError("SVG root has no viewBox")

    return map(float, vb.split()) # (x, y, w, h)


def svg_pad_canvas(root: ET.Element, *padding) -> None:
    """Expand SVG canvas by `pad` on all sides, in SVG user units."""
    padding = unpack_padding(*padding)
    if all(not x for x in padding): return
    left, top, right, bottom = padding
    min_x, min_y, width, height = svg_viewbox(root)

    min_x -= left
    min_y -= top
    width += left + right
    height += top + bottom

    root.set("viewBox", f"{min_x:g} {min_y:g} {width:g} {height:g}")
    root.set("width", f"{width:g}")
    root.set("height", f"{height:g}")

    log.info(f"Padding SVG canvas by {padding} -> [{min_x}, {min_y}, {width}, {height}]")


def svg_add_layers(svg: str, layers, *, insert: str=None,
                    rect_style: dict=None, text_style: dict=None,
                    text_padding: float=12.0, font_size: float=12.0,
                    canvas_padding: float|tuple=None) -> str:
    """Add overlays/underlayments into a SVG tree."""
    ET.register_namespace('', SVG)
    root = ET.fromstring(svg)
    vx, vy, vw, vh = svg_viewbox(root)
    svg_pad_canvas(root, canvas_padding)

    # set default styles
    if rect_style is None:
        rect_style = {
            'stroke': '#d1d5db',
            'stroke-width': '1.5',
            'fill-opacity': '1.0', #'0.12',
        }

    if text_style is None:
        text_style = {
            'font-family': 'Helvetica, sans-serif',
            'font-size': f'{font_size}px',
            'font-weight': '600',
            'fill': '#374151',
            'pointer-events': 'none',
        }

    def css_styles(style): 
        return '; '.join(f'{k}: {v}' for k, v in style.items())

    # find top-level graph
    insert_at = 0
    insert_el = None

    if insert:
        for elem in root.iter():
            if elem.get('id') == insert:  #elem.tag == _svg_tag('g')
                insert_el = elem
                break
        if insert_el is None:
            raise RuntimeError(f"Couldn't find element {insert} in SVG")

        # insert after title/polygon if present
        #for i, child in enumerate(list(graph0)):
        #    if child.tag.endswith('title') or child.tag.endswith('polygon'):
        #        insert_at = i + 1
    else:
        insert_el = root

    # prevent gaps in curved line segments
    line_style = ET.Element(f"{{{SVG}}}style")

    line_style.text = """
        g.edge path,
        g.edge polyline,
        g.edge line {
            stroke-linecap: round;
            stroke-linejoin: round;
        }
        """
        
    insert_el.insert(0, line_style)

    # render all layers
    for layer in layers:
        bbox = layer.global_bbox.flip(y=True).scale(72).translate(y=-vh)
        log.debug(f"Transform bbox '{layer.name}'  {layer.global_bbox} -> {bbox}")

        rect_attrs = {
            'x': f'{bbox.x1:.2f}',
            'y': f'{bbox.y1:.2f}',
            'width': f'{bbox.width:.2f}',
            'height': f'{bbox.height:.2f}',
        }

        # collate styles
        style = dict(rect_style)

        for key in ['fill', 'stroke', 'stroke_width']:
            value = getattr(layer, key, None)
            if value is not None:
                style[key.replace('_','-')] = value

        if layer.rounded:
            if not isinstance(layer.rounded, bool) and \
               isinstance(layer.rounded, (int,float)):
                radius = layer.rounded
            else:
                radius = 10
            style['rx'] = style['ry'] = str(radius)

        # add bounding shape
        rect = ET.Element(svg_tag('rect'), rect_attrs)
        rect.set('style', css_styles(style))
        insert_el.insert(insert_at, rect)
        insert_at += 1

        # add title label
        label = getattr(layer, 'label', '')

        if not label:
            continue

        # collate text styles
        layer_font_name = getattr(layer, 'font_family', None)
        layer_font_size = getattr(layer, 'font_size', font_size)
        layer_font_color = getattr(layer, 'font_color', None)

        style = text_style | {'font-size': f'{layer_font_size}px'}

        if layer_font_name:
            style['font-family'] = layer_font_name
        
        if layer_font_color: 
            style['fill'] = layer_font_color

        if getattr(layer, 'bold', False):
            style['font-weight'] = '900'

        if hasattr(layer, 'padding'):
            layer_pad = layer.padding.get('top', layer.padding.get('y', None))
            if layer_pad is None: layer_pad = text_padding
            layer_pad = max(layer_pad * 72 * 0.5 - layer_font_size * 0.5, 8.0)
        else:
            layer_pad = text_padding

        # split multi-line labels
        lines = str(label).split('\n')
        line_height = 1.5 * layer_font_size

        cx = (bbox.x1 + bbox.x2) / 2.0
        cy = bbox.y1 + layer_pad + layer_font_size * 0.8
        
        text = ET.Element(svg_tag('text'), {
            'x': f'{cx:.2f}',
            'y': f'{cy:.2f}',
            'text-anchor': 'middle',
            'dominant-baseline': 'hanging',
            'class': 'cluster-label',
        })
        
        text.set('style', css_styles(style))

        # <tspan> for each line of text
        for i, line in enumerate(lines):
            tspan = ET.SubElement(text, svg_tag('tspan'), {
                'x': f'{cx:.2f}',
                'dy': '0' if i == 0 else f'{line_height:.2f}px',
            })
            tspan.text = line

        insert_el.insert(insert_at, text)
        insert_at += 1

    ET.indent(root, '  ')
    return ET.tostring(root, encoding='unicode')


def svg_interpolate_curve(x1: float, y1: float, x2: float, y2: float, 
                          t: float, radius: float|tuple) -> tuple[float,float]:
    """
    Interpolate from a->b at t in [0,1], with a bulge that peaks at the midpoint.
    The radius (optionally x/y) controls the curvature amount in screen-space.
    """
    # Limit interp factor
    t = max(0.0, min(1.0, t))

    dx = x2 - x1
    dy = y2 - y1

    # Linear interpolation
    x = x1 + dx * t
    y = y1 + dy * t

    # Perpendicular unit normal
    length = math.hypot(dx, dy)
    if length == 0:
        return (x, y)

    nx = -dy / length
    ny =  dx / length

    # Bulge peaks at t=0.5 and vanishes at endpoints
    bulge = math.sin(math.pi * t)

    # Duplicate radius components for singular case
    if not isinstance(radius, (tuple,list,set)):
        radius = (radius, radius)
        
    # Project radius components onto the normal
    offset = bulge * (radius[0] * nx + radius[1] * ny)
    return (x + nx * offset, y + ny * offset)


def svg_convert(
    input: str | Path,
    output: Optional[str | Path] = None,
    *,
    dpi: Optional[float|tuple] = None,
    x_zoom: Optional[float] = None,
    y_zoom: Optional[float] = None,
    zoom: Optional[float] = None,
    width: Optional[str] = None,
    height: Optional[str] = None,
    top: Optional[str] = None,
    left: Optional[str] = None,
    page_width: Optional[str] = None,
    page_height: Optional[str] = None,
    format: str = "png",
    export_id: Optional[str] = None,
    accept_language: Optional[str] = None,
    keep_aspect_ratio: bool = False,
    background_color: Optional[str] = None,
    stylesheet: Optional[str | Path] = None,
    unlimited: bool = False,
) -> bytes:
    """
    Convert an SVG using rsvg-convert.

    Parameters
    ----------
    input : str | Path
        Input SVG filename.
    output : str | Path | None, optional
        Output filename. If omitted, output is returned as bytes on stdout.
    dpi_x, dpi_y : float, optional
        Pixels per inch for X and Y.
    x_zoom, y_zoom : float, optional
        Horizontal and vertical zoom factors.
    zoom : float, optional
        Uniform zoom factor.
    width, height : str, optional
        Output width and height.
    top, left : str, optional
        Page offsets.
    page_width, page_height : str, optional
        Output page dimensions.
    format : str, default "png"
        Output format: png, pdf, pdf1.7, pdf1.6, pdf1.5, pdf1.4, ps, eps, svg.
    export_id : str, optional
        SVG object id to export.
    accept_language : str, optional
        Accepted languages, e.g. "es-MX,de,en".
    keep_aspect_ratio : bool, default False
        Preserve aspect ratio.
    background_color : str, optional
        CSS color for background.
    stylesheet : str | Path, optional
        CSS stylesheet filename.
    unlimited : bool, default False
        Allow huge SVG files.

    Returns
    -------
    bytes
        Converted output if output is None, otherwise b"".

    Raises
    ------
    FileNotFoundError
        If rsvg-convert is not installed.
    RsvgConvertError
        If conversion fails.
    """
    if shutil.which('rsvg-convert') is None:
        raise FileNotFoundError("Please 'apt install librsvg2-bin' before using svg_convert()")

    input = str(input)
    cmd = ['rsvg-convert']

    def add_opt(flag: str, value):
        if value is not None:
            cmd.extend([flag, str(value)])

    if isinstance(dpi, (tuple,list,set)):
        dpi_x, dpi_y = dpi
    else:
        dpi_x = dpi_y = dpi

    add_opt('-d', dpi_x)
    add_opt('-p', dpi_y)
    add_opt('-x', x_zoom)
    add_opt('-y', y_zoom)
    add_opt('-z', zoom)
    add_opt('-w', width)
    add_opt('-h', height)
    add_opt('--top', top)
    add_opt('--left', left)
    add_opt('--page-width', page_width)
    add_opt('--page-height', page_height)
    add_opt('-f', format)
    add_opt('-i', export_id)
    add_opt('-l', accept_language)
    add_opt('-b', background_color)
    add_opt('-s', stylesheet)

    if keep_aspect_ratio:
        cmd.append('-a')
    if unlimited:
        cmd.append('-u')

    cmd.append(input)

    if output is not None:
        cmd.extend(['-o', str(output)])
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            raise RuntimeError(
                f"rsvg-convert failed with code {result.returncode}: "
                f"{result.stderr.strip() or result.stdout.strip()}"
            )
        return b""

    result = subprocess.run(cmd, capture_output=True)
    if result.returncode != 0:
        stderr = result.stderr.decode('utf-8', errors='replace').strip()
        stdout = result.stdout.decode('utf-8', errors='replace').strip()
        raise RuntimeError(
            f"rsvg-convert failed with code {result.returncode}: "
            f"{stderr or stdout}"
        )

    return result.stdout