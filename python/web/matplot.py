#!/usr/bin/env python3
import os
import io
import re
import math
import base64
import matplotlib

matplotlib.use('SVG')

import matplotlib.pyplot as plt
from matplotlib.backends.backend_svg import FigureCanvasSVG
from matplotlib import font_manager as fm
from ion import logging, pformat


def config_matplotlib():
    """ 
    Configure matplotlib defaults and desired typefaces for math rendering.
    """
    matplotlib.rcParams.update({
        'font.family': 'serif', # 'serif', 'fantasy', 'monospace', 'sans-serif', 'cursive', 'sans serif', 'sans'
        'font.serif': ['CMU Serif'],  # 'Latin Modern Roman' 'NewComputerModern'
        'font.sans-serif': ['CMU Sans Serif'], # 'Noto Traditional Nushu'
        'font.monospace': ['Noto Mono'], # 'Liberation Mono'
        'mathtext.fontset': 'cm', # 'dejavusans', 'dejavuserif', 'cm', 'stix', 'stixsans', or 'custom'
        'svg.fonttype': 'none', # keep <text>, don't convert to paths
        'pdf.fonttype': 3, # Type3 (3) or TrueType (42)
    })

    rc_keys = ['font.family','font.serif','font.sans-serif','font.monospace',
               'mathtext.fontset','mathtext.rm','mathtext.it','mathtext.bf']

    fp_keys = [['serif'], ['sans-serif'], ['monospace']]

    rc = {k : matplotlib.rcParams.get(k) for k in rc_keys}
    fp = {k[0] : str(fm.FontProperties(family=k)).split(':') for k in fp_keys}

    log.debug(f"matplotlib rcParams:\n\n{pformat(rc)}\n")
    log.debug(f"matplotlib font properties:\n\n{pformat(fp)}\n")


def get_renderer(fig):
    if hasattr(fig.canvas, 'get_renderer'):
        return fig.canvas.get_renderer()
    elif hasattr(fig, '_get_renderer'):
        return fig._get_renderer()

    backend = matplotlib.get_backend()

    raise AttributeError(f"Could not find a renderer for the '{backend}' backend.")


def render_math_node(expr: str, display=False, scale=1.0, fontsize=11.0, fill=None):
    expr = strip_math_delimiters(expr.strip())
    dpi = FigureCanvasSVG.fixed_dpi
    fig = plt.figure(figsize=(1,1), dpi=dpi, frameon=bool(fill))
    canvas = FigureCanvasSVG(fig)

    if fill:
        fig.patch.set_color(fill) # '#0F0F0F0F'
        #fig.patch.set_alpha(0.4)

    text = fig.text(0, 0, f"${expr}$", fontsize=fontsize, ha='left', va='baseline')
    bbox = text.get_window_extent(renderer=get_renderer(fig))

    descent_px = max(0, -bbox.y0)
    ascent_px = bbox.y1
    width_px = bbox.width
    height_px = ascent_px + descent_px

    # Make the canvas large enough so nothing gets clipped.
    fig.set_size_inches(width_px / dpi, height_px / dpi)
    #text.set_position((0, descent_px))

    # Put text at the bottom-left of the resized figure
    text.set_position((0, -bbox.y0 / dpi))

    buf = io.StringIO()
    canvas.print_svg(buf)
    plt.close(fig)

    svg = buf.getvalue()
    start = svg.find("<svg")
    if start != -1:
        svg = svg[start:]

    if scale != 1.0:
        svg = re.sub(
            r'(<svg[^>]*)(>)',
            lambda m: m.group(1) + f' transform="scale({scale})"' + m.group(2),
            svg,
            count=1,
        )

    if display:
        return f'<div class="math block">{svg}</div>'

    valign = -(bbox.y0 + math.ceil(fontsize * 0.5)) / fontsize

    return (
        f'<span class="math inline" '
        f'style="display:inline-block; vertical-align:{valign:.6f}px; line-height:0;">'
        f'{svg}'
        f'</span>'
    )


def render_math_svg(html: str) -> str:
    # Match \(...\), \[...\], or $...$
    r"""
    pattern = re.compile(
        r'\\\((.+?)\\\)|\\\[(.+?)\\\]|\$(.+?)\$',
        re.DOTALL
    )"""

    # Ignore dollar-math
    r"""
    pattern = re.compile(
        r'\\\((.+?)\\\)|\\\[(.+?)\\\]',
        re.DOTALL
    )"""

    # allow $...$ only when the opening $ is not followed by a digit
    pattern = re.compile(
        r'\\\((.+?)\\\)|\\\[(.+?)\\\]|(?<!\w)\$(?!\s)([^\n$]+?)(?<!\s)\$(?!\d)',
        re.DOTALL
    )

    def repl(m):
        expr = m.group(1) or m.group(2) or m.group(3)
        display = m.group(2) is not None
        return render_math_svg_node(expr.strip(), inline=not display, fontsize=11, scale=1.0)

    return pattern.sub(repl, html)


def strip_math_delimiters(s: str) -> str:
    s = s.strip()
    if s.startswith(r"\(") and s.endswith(r"\)"):
        return s[2:-2].strip()
    if s.startswith(r"\[") and s.endswith(r"\]"):
        return s[2:-2].strip()
    if s.startswith("$") and s.endswith("$"):
        return s[1:-1].strip()
    return s

def svg_data_uri(svg_text: str) -> str:
    svg_bytes = svg_text.encode("utf-8")
    b64 = base64.b64encode(svg_bytes).decode("ascii")
    return f"data:image/svg+xml;base64,{b64}"

def nudge_svg(svg: str, dx: float, dy: float) -> str:
    def repl(m):
        x = float(m.group(1)) + dx
        y = float(m.group(2)) + dy
        return f'translate({x:.5f} {y:.5f})'
    return re.sub(r'translate\(([-\d.]+)\s+([-\d.]+)\)', repl, svg, count=1)

    
log = logging.getLogger(__name__)

__all__ = ['config_matplotlib', 'render_math_svg']
