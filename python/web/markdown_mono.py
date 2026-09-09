#!/usr/bin/env python3
from __future__ import annotations

import argparse
import html
import os
import io
import re
import yaml
import math
import base64
import shutil
import warnings
import ziamath as zm

from pathlib import Path
from urllib.parse import urlparse
from xml.etree import ElementTree as ET
from dataclasses import dataclass, field
from ion import logging, pformat
#from bs4 import BeautifulSoup

from weasyprint import HTML, CSS
from markdown_it import MarkdownIt
from markdown_it.token import Token

try:
    from mdit_py_plugins.attrs import attrs_plugin
    from mdit_py_plugins.admon import admon_plugin
    from mdit_py_plugins.anchors import anchors_plugin
    from mdit_py_plugins.deflist import deflist_plugin
    from mdit_py_plugins.footnote import footnote_plugin
    from mdit_py_plugins.container import container_plugin
    from mdit_py_plugins.tasklists import tasklists_plugin
    from mdit_py_plugins.dollarmath import dollarmath_plugin
    from mdit_py_plugins.front_matter import front_matter_plugin
    from mdit_py_plugins.superscript import superscript_plugin
    from mdit_py_plugins.subscript import sub_plugin
except Exception as error:
    warnings.warn(f"Failed to import markdown mdit_py_plugins, please make sure it is installed (error - {error})")
    footnote_plugin = None
    tasklists_plugin = None
    deflist_plugin = None
    dollarmath_plugin = None

try:
    import matplotlib as mpl
    mpl.use("SVG")
    import matplotlib.pyplot as plt
    #from mpl.backends.backend_agg import FigureCanvasAgg
    from matplotlib.backends.backend_svg import FigureCanvasSVG
    from matplotlib import font_manager as fm
except Exception as error:
    warnings.warn(f"Failed to import matplotlib with SVG backend — math equations in PDFs will not render correctly (error - {error})")
    FigureCanvasSVG = None
    plt = None
    mpl = None

'''
mpl.rcParams.update({
    "mathtext.fontset": "stix",
    "font.family": "STIXGeneral",
    "svg.fonttype": "none",   # keep <text>, don't convert to paths
    "pdf.fonttype": 42,
})

mpl.rcParams.update({
    "mathtext.fontset": "stix",
    "font.family": "STIXGeneral",
    "svg.fonttype": "none",
})
'''

mpl.rcParams.update({
    "font.family": "serif", # 'serif', 'fantasy', 'monospace', 'sans-serif', 'cursive', 'sans serif', 'sans'
    "font.serif": ["CMU Serif"],  # 'Latin Modern Roman' 'NewComputerModern'
    "font.sans-serif": ["CMU Sans Serif"], # 'Noto Traditional Nushu'
    "font.monospace": ["Noto Mono"], # 'Liberation Mono'
    "mathtext.fontset": "cm", # 'dejavusans', 'dejavuserif', 'cm', 'stix', 'stixsans', or 'custom'
    "svg.fonttype": "none", # keep <text>, don't convert to paths
    "pdf.fonttype": 3, # Type3 (3) or TrueType (42)
})

print("\n\nmatplotlib rcParams:")
for k in ["font.family","font.serif","font.sans-serif","font.monospace","mathtext.fontset","mathtext.rm","mathtext.it","mathtext.bf"]:
    print(k, "=", mpl.rcParams.get(k))

print("\n\nmatplotlib matched fonts:")
for name in [["serif"], ["sans-serif"], ["monospace"]]:
    fp = fm.FontProperties(family=name)
    print(name, "->", fm.findfont(fp))


@dataclass
class Heading:
    level: int
    title: str
    slug: str
    file_index: int
    order: int
    anchor: str


@dataclass
class DocFile:
    path: Path
    title: str
    body_md: str
    meta: dict = field(default_factory=dict)

def escape_html(s: str) -> str:
    return (
        s.replace("&", "&amp;")
         .replace("<", "&lt;")
         .replace(">", "&gt;")
         .replace('"', "&quot;")
    )




def figure_caption_plugin(md: MarkdownIt):
    default_image = md.renderer.rules["image"]

    def image_renderer(tokens, idx, options, env):
        token = tokens[idx]

        # No alt => normal image
        if not token.children:
            return default_image(tokens, idx, options, env)

        # Render the normal <img ...> with attrs preserved
        img_html = default_image(tokens, idx, options, env)

        # Render caption from inline markdown inside the alt text
        caption_html = md.renderer.renderInline(token.children, options, env)

        return (
            f'<figure class="md-figure">'
            f"{img_html}"
            f"<figcaption>{caption_html}</figcaption>"
            f"</figure>"
        )

    md.renderer.rules["image"] = image_renderer
    return md


def slugify(text: str) -> str:
    text = text.strip().lower()
    text = re.sub(r"[^\w\s-]", "", text)
    text = re.sub(r"[\s_-]+", "-", text)
    return text.strip("-") or "section"


def unique_slug(base: str, used: dict[str, int]) -> str:
    n = used.get(base, 0)
    used[base] = n + 1
    return base if n == 0 else f"{base}-{n+1}"


def is_external_url(url: str) -> bool:
    if not url:
        return False
    p = urlparse(url)
    return p.scheme in ("http", "https")


def parse_front_matter(text: str) -> tuple[dict, str]:
    if text.startswith("---\n"):
        m = re.match(r"^---\n(.*?)\n---\n(.*)$", text, flags=re.S)
        if m:
            meta = yaml.safe_load(m.group(1)) or {}
            return meta, m.group(2)
    return {}, text


def file_anchor(file_index: int, slug: str) -> str:
    return slug if not file_index else f"f{file_index}-{slug}"

'''
def footnote_reference_open(tokens, idx, options, env, renderer):
    n = env.setdefault("_footnote_n", 0) + 1
    env["_footnote_n"] = n

    # remember the number for the matching close/backref
    env["_current_footnote_n"] = n

    return (
        '<section class="footnotes">\n'
        '<ol class="footnotes-list">\n'
        f'<li id="fn{n}" class="footnote-item">'
    )

def footnote_reference_close(tokens, idx, options, env, renderer):
    n = env.get("_current_footnote_n", 0)
    return (
        f' <a href="#fnref{n}" class="footnote-backref">↩</a>'
        "</li>\n"
        "</ol>\n"
        "</section>\n"
    )
'''



def install_inline_footnotes(md):
    def footnote_reference_open(tokens, idx, options, env):
        label = tokens[idx].meta.get("label", str(env.setdefault("_footnote_n", 0) + 1))

        if not env.get("_footnotes_opened"):
            env["_footnotes_opened"] = True
            env["_footnote_n"] = 0
            return (
                '<section class="footnotes">\n'
                '<ol class="footnotes-list">\n'
                f'<li class="footnote-item" id="fn{label}">'
            )

        return f'<li class="footnote-item" id="fn{label}">'

    def footnote_reference_close(tokens, idx, options, env):
        out = "</li>\n"
        next_type = tokens[idx + 1].type if idx + 1 < len(tokens) else None

        if next_type != "footnote_reference_open":
            out += "</ol>\n</section>\n"
            env["_footnotes_opened"] = False

        return out

    md.renderer.rules["footnote_reference_open"] = footnote_reference_open
    md.renderer.rules["footnote_reference_close"] = footnote_reference_close
    md.renderer.rules["footnote_anchor"] = lambda tokens, idx, options, env: ""





def make_markdown_it() -> MarkdownIt:
    md = MarkdownIt("commonmark", {"html": True, "linkify": True, "typographer": True, 'alerts': True})

    md.enable(['table', 'linkify', 'replacements', 'smartquotes'])

    # parse/syntax plugins first
    md.use(footnote_plugin, move_to_end=False)

    if tasklists_plugin:
        md.use(tasklists_plugin)
    if deflist_plugin:
        md.use(deflist_plugin)
    if dollarmath_plugin:
        md.use( 
            dollarmath_plugin,
            allow_labels=True,
            allow_space=True,
            allow_digits=True,
            double_inline=False,
            renderer=lambda md: None,
        )

    md.use(superscript_plugin)
    md.use(sub_plugin)

    # https://mdit-py-plugins.readthedocs.io
    md.use(admon_plugin)
    md.use(container_plugin, name='container')

    # plugins that reshape inline output
    md.use(attrs_plugin) # only applies to inline elements
    md.use(figure_caption_plugin)

    # your renderer overrides last
    install_inline_footnotes(md)

    md.renderer.rules["math_inline"] = render_math_inline
    md.renderer.rules["math_block"] = render_math_block

    return md


def copy_asset(src: Path, asset_dir: Path) -> str:
    asset_dir.mkdir(parents=True, exist_ok=True)
    dst = asset_dir / src.name
    if src.resolve() != dst.resolve():
        shutil.copy2(src, dst)
    return dst.name


def rewrite_image_srcs(html_text: str, src_file: Path, asset_dir: Path) -> str:
    def repl(m: re.Match) -> str:
        attrs = m.group(1)
        src_m = re.search(r'src="([^"]+)"', attrs)
        if not src_m:
            return m.group(0)
        src = src_m.group(1)

        if is_external_url(src) or src.startswith("data:"):
            return m.group(0)

        img_path = (src_file.parent / src).resolve()
        if not img_path.exists():
            return m.group(0)

        new_name = copy_asset(img_path, asset_dir)
        attrs = attrs.replace(f'src="{src}"', f'src="assets/{new_name}"')
        return f"<img{attrs}>"

    return re.sub(r"<img([^>]*)>", repl, html_text)


def add_blank_targets(html_text: str) -> str:
    def repl(m: re.Match) -> str:
        attrs = m.group(1)
        href_m = re.search(r'href="([^"]+)"', attrs)
        if not href_m:
            return m.group(0)
        href = href_m.group(1)
        if is_external_url(href) and "target=" not in attrs:
            attrs = attrs.rstrip() + ' target="_blank" rel="noopener noreferrer"'
        return f"<a{attrs}>"

    return re.sub(r"<a([^>]*)>", repl, html_text)


r'''
def wrap_sections(html_text: str) -> str:
    pattern = r'(<h([1-6])\s+id="([^"]+)">.*?</h\2>)'
    parts = re.split(pattern, html_text, flags=re.S)

    if len(parts) == 1:
        return html_text

    out = []
    stack: list[tuple[int, list[str]]] = []
    current_level = None

    def flush(level: int | None, buf: list[str]):
        if not buf:
            return
        cls = f"section level-{level}" if level else "section"
        out.append(f'<section class="{cls}">')
        out.extend(buf)
        print(f"\n\nSECTION LEVEL-{level} ---\n\n{buf}\n\nEND SECTION LEVEL-{level}\n\n")
        out.append("</section>")

    i = 0
    while i < len(parts):
        chunk = parts[i]
        if not chunk:
            i += 1
            continue

        if re.match(r"<h([1-6])\s+id=", chunk):
            level = int(re.search(r"<h([1-6])", chunk).group(1))
            if stack:
                prev_level, buf = stack.pop()
                flush(prev_level, buf)
            stack.append((level, [chunk]))
            current_level = level
        else:
            if stack:
                stack[-1][1].append(chunk)
            else:
                out.append(chunk)
        i += 1

    while stack:
        level, buf = stack.pop()
        flush(level, buf)

    return "\n".join(out)
'''


HEADING_RE = re.compile(r'<h([1-6])([^>]*)>(.*?)</h\1>', re.S)
SKIP_BLOCK_RE = re.compile(r'(<(pre|code|script|style)\b.*?>.*?</\2>)', re.S | re.I)

def wrap_sections(html_text: str) -> str:
    out = []
    pos = 0
    stack = []

    for skip in SKIP_BLOCK_RE.finditer(html_text):
        chunk_start, chunk_end = skip.start(), skip.end()
        chunk = html_text[pos:chunk_start]

        out.append(_wrap_heading_region(chunk, stack))

        out.append(skip.group(1))
        pos = chunk_end

    out.append(_wrap_heading_region(html_text[pos:], stack))

    while stack:
        out.append("</section>")
        stack.pop()

    return "".join(out)

def _wrap_heading_region(text: str, stack: list[int]) -> str:
    out = []
    pos = 0

    for m in HEADING_RE.finditer(text):
        level = int(m.group(1))

        out.append(text[pos:m.start()])

        while stack and stack[-1] >= level:
            out.append("</section>")
            stack.pop()

        out.append(f'<section class="section level-{level}">')
        out.append(m.group(0))
        stack.append(level)

        pos = m.end()

    out.append(text[pos:])
    return "".join(out)

def fix_internal_heading_links(html_text: str, file_map: dict[str, str]) -> str:
    def repl(m: re.Match) -> str:
        href = m.group(1)
        if href.startswith("#"):
            return m.group(0)
        if "#" in href:
            path, frag = href.split("#", 1)
            if path in file_map:
                return f'href="#{file_map[path]}-{frag}"'
        return m.group(0)

    return re.sub(r'href="([^"]+)"', lambda m: repl(m), html_text)


def build_nav(headings: list[Heading]) -> str:
    if not headings:
        return ""

    out = ['<nav class="doc-nav">', '<div class="nav-title">Contents</div>']
    prev_level = 0

    for h in headings:
        while prev_level > h.level:
            out.append("</ul>")
            prev_level -= 1
        while prev_level < h.level:
            out.append("<ul>")
            prev_level += 1
        out.append(
            f'<li><a href="#{html.escape(h.anchor)}">{html.escape(h.title)}</a></li>'
        )

    while prev_level > 0:
        out.append("</ul>")
        prev_level -= 1

    out.append("</nav>")
    return "\n".join(out)


def build_pdf_toc(headings: list[Heading]) -> str:
    rows = ['<section class="toc-page">', '<h1>Contents</h1>', '<div class="toc-list">']
    for h in headings:
        indent = (h.level - 1) * 16
        rows.append(
            f'<div class="toc-item level-{h.level}" style="padding-left:{indent}px">'
            f'<a href="#{html.escape(h.anchor)}">{html.escape(h.title)}</a>'
            f'</div>'
        )
    rows.append("</div></section>")
    return "\n".join(rows)


def render_markdown_file(
    doc: DocFile,
    md: MarkdownIt,
    file_index: int,
    used_slugs: dict[str, int],
    headings: list[Heading],
) -> str:
    env = {}
    tokens = md.parse(doc.body_md, env)

    # First pass: assign IDs to headings and collect them
    order = 0
    for i, tok in enumerate(tokens):
        if tok.type == "heading_open":
            inline = tokens[i + 1] if i + 1 < len(tokens) and tokens[i + 1].type == "inline" else None
            if not inline:
                continue
            title = inline.content.strip()
            level = int(tok.tag[1])
            slug = unique_slug(slugify(title), used_slugs)
            anchor = file_anchor(file_index, slug)
            tok.attrSet("id", anchor)
            headings.append(
                Heading(
                    level=level,
                    title=title,
                    slug=slug,
                    file_index=file_index,
                    order=order,
                    anchor=anchor,
                )
            )
            order += 1

    #for t in tokens:
    #  print(t.type, t.tag, t.content, t.meta)

    '''
    out = []
    footnotes_open = False

    for i, token in enumerate(tokens):
        if token.type == "footnote_reference_open" and not footnotes_open:
            footnotes_open = True

        out.append(md.renderer.render([token], md.options, env))

        if token.type == "footnote_reference_close":
            next_type = tokens[i + 1].type if i + 1 < len(tokens) else None
            if next_type != "footnote_reference_open" and footnotes_open:
                out.append("</ol>\n</section>\n")
                footnotes_open = False

    rendered = ''.join(out)
    '''
    rendered = md.renderer.render(tokens, md.options, env)

    #if env.get("_footnotes_opened"):
    #    rendered += "</ol>\n</section>\n"

    rendered = add_blank_targets(rendered)
    rendered = rewrite_image_srcs(rendered, doc.path, Path("dist") / "assets")
    rendered = wrap_sections(rendered)
    rendered = rendered.replace('<table>', '<div class="table-responsive"><table class="table table-sm table-bordered">')
    rendered = rendered.replace('</table>', '</table></div>')

    return f'<article class="doc-file" data-source="{html.escape(doc.path.name)}">{rendered}</article>'


EXTRA_CSS = """
.markdown-alert {
  margin: 1rem 0;
  padding: 0.9rem 1rem;
  border-left: 4px solid;
  border-radius: 0.4rem;
  line-height: 1.5;
}

.markdown-alert p {
  margin: 0.35rem 0 0;
}

.markdown-alert-title {
  margin: 0;
  font-weight: 700;
}

.markdown-alert-note {
  background: #eef5ff;
  border-color: #4c9aff;
  color: #1f3b66;
}

.markdown-alert-tip {
  background: #eefaf1;
  border-color: #2da44e;
  color: #1f4d2f;
}

.markdown-alert-important {
  background: #f4efff;
  border-color: #8250df;
  color: #3e2b6f;
}

.markdown-alert-warning {
  background: #fff8e6;
  border-color: #d29922;
  color: #6b4e00;
}

.markdown-alert-caution {
  background: #fff0f0;
  border-color: #d1242f;
  color: #7a1f28;
}

.container {
  margin: 1rem 0;
}

.admonition {
  margin: 1rem 0;
  border: 1px solid #d0d7de;
  border-left-width: 4px;
  border-radius: 6px;
  background: #f6f8fa;
  overflow: hidden;
}

.admonition-title {
  display: flex;
  align-items: center;
  gap: 0.5rem;
  margin: 0;
  padding: 0.75rem 1rem;
  font-weight: 700;
  background: rgba(0, 0, 0, 0.03);
}

.admonition p {
  margin: 0;
  padding: 0.75rem 1rem 1rem;
}

.admonition-title::before {
  content: "";
  display: inline-block;
  width: 1em;
  height: 1.1em;
  flex: 0 0 1em;
  background-color: currentColor;
  -webkit-mask: no-repeat center / contain;
  mask: no-repeat center / contain;
}

/* warning */
.admonition.warning {
  border-left-color: #f0ad4e;
  color: #8a5a00;
}
.admonition.warning .admonition-title::before {
  -webkit-mask-image: url("/assets/icons/exclamation-triangle.svg");
  mask-image: url("/assets/icons/exclamation-triangle.svg");
}

/* note */
.admonition.note {
  border-left-color: #0d6efd;
  color: #0b3d91;
}
.admonition.note .admonition-title::before {
  -webkit-mask-image: url("/assets/icons/arrow-down-circle.svg");
  mask-image: url("/assets/icons/arrow-down-circle.svg");
}

/* collapsible state */
.admonition.is-collapsible .admonition-title {
  cursor: pointer;
  user-select: none;
}

.admonition.is-collapsible .admonition-title::after {
  content: "▸";
  margin-left: auto;
  opacity: 0.7;
}

.admonition.is-collapsible.collapsible-closed {
  opacity: 0.95;
}

.admonition.is-collapsible.collapsible-open {
  box-shadow: 0 1px 0 rgba(0, 0, 0, 0.04);
}

/* optional: tweak open/closed title look */
.admonition.is-collapsible.collapsible-closed .admonition-title::after {
  content: "▸";
  margin-left: auto;
  opacity: 0.7;
}

.admonition.is-collapsible.collapsible-open .admonition-title::after {
  content: "▾";
  margin-left: auto;
  opacity: 0.7;
}

.admonition.is-collapsible.collapsible-closed > :not(.admonition-title) {
  display: none;
}

.admonition.is-collapsible.collapsible-closed > p:not(.admonition-title) {
  display: none;
}

.admonition.is-collapsible.collapsible-open > p:not(.admonition-title) {
  display: block;
}

"""

EXTRA_CSS_WEB = """

.markdown-alert-title::before {
  display: inline-block;
  margin-right: 0.45rem;
  font-weight: 700;
}

.markdown-alert-note .markdown-alert-title::before { content: "»"; }
.markdown-alert-tip .markdown-alert-title::before { content: "🔷"; }
.markdown-alert-important .markdown-alert-title::before { content: "🟪"; }
.markdown-alert-warning .markdown-alert-title::before { content: "⚠"; }
.markdown-alert-caution .markdown-alert-title::before { content: "🟥"; }

"""

EXTRA_CSS_DARK = """
.dark .markdown-alert-note {
  background: #10233d;
  color: #d7e6ff;
}

.dark .markdown-alert-tip {
  background: #102b1a;
  color: #d5f5de;
}

.dark .markdown-alert-important {
  background: #23163d;
  color: #e5d9ff;
}

.dark .markdown-alert-warning {
  background: #3a2c10;
  color: #ffe7b3;
}

.dark .markdown-alert-caution {
  background: #3a1518;
  color: #ffd2d6;
}
"""

"""
.icon {
  display: inline-block;
  width: 1em;
  height: 1em;
  background-color: currentColor;
  -webkit-mask: no-repeat center / contain;
  mask: no-repeat center / contain;
}

.icon-warning {
  -webkit-mask-image: url("/icons/warning.svg");
  mask-image: url("/icons/warning.svg");
}
"""

"""

@media print {
  .markdown-alert-title::before {
    content: "";
    width: 0.65em;
    height: 0.65em;
    border-radius: 50%;
    background: currentColor;
    display: inline-block;
    vertical-align: middle;
    margin-top: 0em;
    transform: translateY(-0.1em);
  }
}

"""


EXTRA_CSS_PDF = """

.markdown-alert {
  margin: 1rem 0;
  padding: 0.9rem 1rem;
  border: 1px solid #d0d7de;
  border-left-width: 4px;
  border-radius: 6px;
  background: #f6f8fa;
}

.markdown-alert-title {
  display: flex;
  align-items: center;
  gap: 0.5rem;
  margin: 0 0 0.35rem 0;
  font-weight: 700;
}

.markdown-alert p {
  margin: 0.35rem 0 0;
}

.markdown-alert-title::before {
  content: "";
  display: inline-block;
  width: 1em;
  height: 1em;
  background-color: currentColor;
  -webkit-mask: no-repeat center / contain;
  mask: no-repeat center / contain;
}

@media screen {
  .markdown-alert-title::before {
    background-color: currentColor;
    -webkit-mask-image: url("/assets/icons/arrow-down-circle.svg");
    mask-image: url("/assets/icons/arrow-down-circle.svg");
  }
}

@media print {
  .markdown-alert-title {
    gap: 0;
  }

  .markdown-alert-title::before {
    content: none;
    display: none;
  }
}

.markdown-alert-tip {
  border-left-color: #198754;
  color: #1f5a3a;
}
.markdown-alert-tip .markdown-alert-title::before {
  -webkit-mask-image: url("assets/icons/arrow-down-circle.svg");
  mask-image: url("assets/icons/arrow-down-circle.svg");
}

.markdown-alert-important {
  border-left-color: #6f42c1;
  color: #4b2f86;
}
.markdown-alert-important .markdown-alert-title::before {
  -webkit-mask-image: url("assets/icons/arrow-down-circle.svg");
  mask-image: url("assets/icons/arrow-down-circle.svg");
}

.markdown-alert-warning {
  border-left-color: #d39e00;
  color: #7a5a00;
}
.markdown-alert-warning .markdown-alert-title::before {
 -webkit-mask-image: url("assets/icons/arrow-down-circle.svg");
  mask-image: url("assets/icons/arrow-down-circle.svg");
}

.markdown-alert-caution {
  border-left-color: #dc3545;
  color: #8a1f2d;
}
.markdown-alert-caution .markdown-alert-title::before {
 -webkit-mask-image: url("assets/icons/arrow-down-circle.svg");
  mask-image: url("assets/icons/arrow-down-circle.svg");
}

.dark .markdown-alert {
  background: #141820;
  border-color: #2a3441;
}

.dark .markdown-alert-note { color: #9ec5fe; }
.dark .markdown-alert-tip { color: #7ddc9a; }
.dark .markdown-alert-important { color: #c8a8ff; }
.dark .markdown-alert-warning { color: #ffd479; }
.dark .markdown-alert-caution { color: #ff9aa8; }

"""

def build_web_page(title: str, nav_html: str, body_html: str) -> str:
    return f"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>{html.escape(title)}</title>

  <link href="https://cdn.jsdelivr.net/npm/bootstrap@5.3.3/dist/css/bootstrap.min.css" rel="stylesheet">

  <script>
    window.MathJax = {{
      tex: {{
        inlineMath: [['$', '$'], ['\\\\(', '\\\\)']],
        displayMath: [['$$', '$$'], ['\\\\[', '\\\\]']]
      }},
      svg: {{ fontCache: 'global' }}
    }};
  </script>
  <script defer src="https://cdn.jsdelivr.net/npm/mathjax@3/es5/tex-svg.js"></script>
  <script>
    // TODO put this in separate JS, load it with 'defer'
    document.addEventListener("DOMContentLoaded", () => {{
      document.addEventListener("click", (e) => {{
        const title = e.target.closest(".admonition.is-collapsible .admonition-title");
        if (!title) return;

        const box = title.parentElement;
        box.classList.toggle("collapsible-open");
        box.classList.toggle("collapsible-closed");
      }});
    }});
  </script>
  
  <style>
    :root {{
      --doc-max-width: 980px;
      --section-gap: 20px;
    }}

    body {{
      background: #f8f9fa;
    }}

    .page-shell {{
      display: grid;
      grid-template-columns: 280px minmax(0, 1fr);
      gap: 24px;
      max-width: 1600px;
      margin: 0 auto;
      padding: 24px;
    }}

    .doc-nav {{
      position: sticky;
      top: 24px;
      align-self: start;
      padding: 16px;
      background: #fff;
      border: 1px solid #dee2e6;
      border-radius: 12px;
      max-height: calc(100vh - 48px);
      overflow: auto;
    }}

    .doc-nav .nav-title {{
      font-weight: 700;
      margin-bottom: 8px;
    }}

    .doc-nav ul {{
      list-style: none;
      padding-left: 16px;
      margin: 0;
    }}

    .doc-nav li {{
      margin: 4px 0;
    }}

    .doc-nav a {{
      text-decoration: none;
    }}

    .doc-main {{
      max-width: var(--doc-max-width);
      width: 100%;
    }}

    .doc-file > .section {{
      background: #fff;
      border: 1px solid #e9ecef;
      border-radius: 16px;
      padding: 24px;
      margin-bottom: var(--section-gap);
      box-shadow: 0 1px 2px rgba(0,0,0,.03);
    }}

    .section.level-1 {{ padding-top: 28px; }}
    .section.level-2 {{ padding-top: 20px; }}
    .section.level-3 {{ padding-top: 16px; }}

    .figure-wide img,
    img.figure-wide {{
      width: 100%;
      max-height: 70vh;
      object-fit: contain;
    }}

    .figure-medium img,
    img.figure-medium {{
      max-width: 75%;
      height: auto;
    }}

    .figure-small img,
    img.figure-small {{
      max-width: 50%;
      height: auto;
    }}

    img {{
      max-width: 100%;
      height: auto;
    }}

    table {{
      width: 100%;
    }}

    pre {{
      background: #f8f9fa;
      padding: 1rem;
      border-radius: 10px;
      overflow: auto;
    }}

    .math-display {{
      overflow-x: auto;
    }}

    .page-break {{
      break-before: page;
      page-break-before: always;
    }}

    @media (max-width: 992px) {{
      .page-shell {{ grid-template-columns: 1fr; }}
      .doc-nav {{ position: static; max-height: none; }}
    }}

    @media print {{
      .doc-nav {{ display: none; }}
      body {{ background: white; }}
      .doc-file > .section {{
        box-shadow: none;
        border: none;
        padding-left: 0;
        padding-right: 0;
      }}
      a[href^="http"]::after {{
        content: " (" attr(href) ")";
        font-size: 0.8em;
      }}
      .no-print {{
        display: none !important;
      }}
    }}

    {EXTRA_CSS}
    {EXTRA_CSS_WEB}
  </style>
</head>
<body>
  <div class="page-shell">
    {nav_html}
    <main class="doc-main">
      {body_html}
    </main>
  </div>
</body>
</html>"""




'''
def build_pdf_styles() -> CSS:
    return CSS(string=r"""
      @page {
        size: A4;
        margin: 18mm 16mm 20mm 16mm;

        @bottom-center {
          content: counter(page);
          font-size: 9pt;
          color: #666;
        }
      }

      html {
        font-family: "Liberation Serif", "Times New Roman", serif;
        font-size: 11pt;
        line-height: 1.45;
        color: #111;
      }

      h1, h2, h3, h4, h5, h6 {
        font-family: "Liberation Sans", "Arial", sans-serif;
        line-height: 1.2;
        page-break-after: avoid;
        page-break-inside: avoid;
      }

      h1 { font-size: 22pt; bookmark-level: 1; }
      h2 { font-size: 16pt; bookmark-level: 2; }
      h3 { font-size: 13pt; bookmark-level: 3; }
      h4 { font-size: 11.5pt; bookmark-level: 4; }
      h5 { bookmark-level: 5; }
      h6 { bookmark-level: 6; }

      .doc-nav { display: none; }

      .toc-page {
        break-after: page;
        page-break-after: always;
      }

      .toc-list {
        margin-top: 8mm;
      }

      .toc-item {
        display: flex;
        justify-content: space-between;
        gap: 8mm;
        margin: 2mm 0;
      }

      .section {
        margin: 0 0 10mm 0;
        padding: 0;
      }

      p, ul, ol, table, pre, blockquote {
        orphans: 3;
        widows: 3;
      }

      img {
        max-width: 100%;
        max-height: 220mm;
        object-fit: contain;
        break-inside: avoid;
        page-break-inside: avoid;
      }

      .figure-wide img,
      img.figure-wide {
        max-height: 235mm;
      }

      .figure-medium img,
      img.figure-medium {
        max-width: 75%;
      }

      .figure-small img,
      img.figure-small {
        max-width: 50%;
      }

      table {
        width: 100%;
        border-collapse: collapse;
        font-size: 10pt;
      }

      th, td {
        border: 0.5pt solid #bbb;
        padding: 4pt 6pt;
        vertical-align: top;
      }

      th {
        background: #f2f2f2;
      }

      pre {
        white-space: pre-wrap;
        word-break: break-word;
      }

      a {
        color: #0b57d0;
        text-decoration: none;
      }

      .math-display {
        text-align: center;
        margin: 0.8em 0;
      }

      .page-break {
        break-before: page;
      }
    """)
'''
#     line-height: 1.45;
# "Source Serif 4", "Libre Baskerville", "Crimson Text", "Times New Roman", s

'''

span.math.inline {
  display: inline;
  white-space: nowrap;
  vertical-align: -0.15em;
}

div.math.block {
  text-align: center;
  margin: 1em 0;
}

div.math.block svg.math-svg {
  max-width: 100%;
  height: auto;
  display: inline-block;
}
'''

'''

span.math.inline svg.math-svg {
  height: 1.15em;
  width: auto;
  display: inline-block;
  vertical-align: -0.2em;
}
align-items: baseline;
  vertical-align: -0.15em;
  line-height: 1;
'''

# 8/21/26
'''
span.math.inline {
  display: inline;
  white-space: nowrap;
  line-height: 1;
}

div.math.block {
  text-align: center;
  margin: 1em 0;
}

div.math.block svg.math-svg {
  max-width: 100%;
  height: auto;
  display: inline-block;
}
'''

'''

span.math.inline svg {
  display: inline-block;
  height: 1em;
  width: auto;
  overflow: visible;
}
'''

'''
span.math.inline {
  white-space: nowrap;
}

span.math.inline svg {
  height: 1em;
  width: auto;
  overflow: visible;
  vertical-align: -0.15em;
}
'''
# @page { size: letter; margin: 18mm 16mm 20mm 16mm; }
# @page { size: A4; margin: 18mm 16mm 20mm 16mm; }

def build_pdf_styles() -> str:
    #return CSS(string=r"""
    return """
      @page { size: letter; margin: 18mm 16mm 20mm 16mm; }

      html {
        font-family: "CMU Serif", "Latin Modern Roman", serif;
        font-size: 11pt;
        line-height: 1;
        color: #111;
      }

      h1, h2, h3, h4, h5, h6 {
        font-family: "Source Sans 3", "Inter", "Helvetica Neue", Arial, sans-serif;
        line-height: 1.2;
      }

img {
  max-width: 100%;
  height: auto;
}

span.math.inline {
  white-space: nowrap;
  display: inline-flex;
  align-items: baseline;
}

span.math.inline svg {
  width: auto;
  overflow: visible;
}

div.math.block {
  display: block;
  text-align: center;
  margin: 1em 0;
}

div.math.block svg {
  display: inline-block;
  max-width: 100%;
  overflow: visible;
}

""" + EXTRA_CSS + EXTRA_CSS_PDF
   # """)


'''
def build_pdf_styles() -> CSS:
    return CSS(string="""
      @page { size: A4; margin: 18mm; }
      html, body { font-family: serif; font-size: 11pt; line-height: 1.4; }
      h1, h2, h3, h4, h5, h6 { font-family: sans-serif; }
      img { max-width: 100%; height: auto; }
      table { width: 100%; border-collapse: collapse; }
      th, td { border: 1px solid #bbb; padding: 4px; }
    """)
'''
'''
def build_pdf_styles() -> CSS:
    return CSS(string=r"""
      @page { size: A4; margin: 18mm; }

      html, body {
        font-family: serif;
        font-size: 11pt;
        line-height: 1.4;
        color: #111;
      }

      h1, h2, h3, h4, h5, h6 {
        font-family: sans-serif;
        line-height: 1.2;
      }

      img { max-width: 100%; height: auto; }

      table {
        width: 100%;
        border-collapse: collapse;
      }

      th, td {
        border: 1px solid #bbb;
        padding: 4px 6px;
      }
    """)
'''

def build_pdf_html(title: str, nav_html: str, body_html: str, styles: str) -> str:
    return replace_math_nodes_with_svg(f"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>{html.escape(title)}</title>
  <style>
    {styles}
  </style>
</head>
<body>
  <main>
    {body_html}
  </main>
</body>
</html>""")

def build_web_html_min(title: str, nav_html: str, body_html: str) -> str:
    return f"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <title>{html.escape(title)}</title>
  <script>
window.MathJax = {{
    tex: {{
    inlineMath: [['\\\\(', '\\\\)']],
    displayMath: [['\\\\[', '\\\\]']]
    }},
    options: {{
      processHtmlClass: 'math',
      ignoreHtmlClass: 'no-math'
    }},
    svg: {{ fontCache: 'global' }}
  }};
  </script>
  <script defer src="https://cdn.jsdelivr.net/npm/mathjax@3/es5/tex-svg.js"></script>
  <style>
    {EXTRA_CSS}
    {EXTRA_CSS_WEB}
  </style>
</head>
<body>
  <main>{body_html}</main>
</body>
</html>"""



def _svg_to_data_uri(svg_text: str) -> str:
    svg_bytes = svg_text.encode("utf-8")
    b64 = base64.b64encode(svg_bytes).decode("ascii")
    return f"data:image/svg+xml;base64,{b64}"


def render_math_inline(tokens, idx, options, env):
    return f"\\({tokens[idx].content}\\)"

def render_math_block(tokens, idx, options, env):
    return f"\\[{tokens[idx].content}\\]"

def _strip_math_delimiters(s: str) -> str:
    s = s.strip()
    if s.startswith(r"\(") and s.endswith(r"\)"):
        return s[2:-2].strip()
    if s.startswith(r"\[") and s.endswith(r"\]"):
        return s[2:-2].strip()
    if s.startswith("$") and s.endswith("$"):
        return s[1:-1].strip()
    return s


"""
def render_math_to_svg_fragment(expr: str, display: bool = False, scale: float = 1.0) -> str:
    expr = _strip_math_delimiters(expr)

    fig = plt.figure(figsize=(0.01, 0.01))
    fig.patch.set_alpha(0.0)

    fontsize = 11 #18 if not display else 16
    txt = fig.text(0, 0, f"${expr}$", fontsize=fontsize)

    canvas = FigureCanvasAgg(fig)
    canvas.draw()
    renderer = canvas.get_renderer()

    bbox = txt.get_window_extent(renderer=renderer)#.expanded(1.08, 1.20)

    buf = io.StringIO()
    fig.savefig(
        buf,
        format="svg",
        transparent=True,
        bbox_inches=bbox.transformed(fig.dpi_scale_trans.inverted()),
        pad_inches=0.0,
    )
    plt.close(fig)

    '''
    svg = buf.getvalue()
    start = svg.find("<svg")
    svg = svg[start:] if start != -1 else svg

    svg = re.sub(
        r'(<svg[^>]*)(>)',
        lambda m: m.group(1) + f' transform="scale({scale})"' + m.group(2),
        svg,
        count=1,
    )
    return svg
    '''
    svg = buf.getvalue()
    start = svg.find("<svg")
    return svg[start:] if start != -1 else svg
"""

'''
 text = fig.text(0, 0, f"${expr}$", fontsize=fontsize, ha='left', va='baseline')
    #w, h, descent = renderer.get_text_width_height_descent(text.get_text(), text.get_font_properties(), ismath=True)
    base_extents = text.get_window_extent(renderer=renderer, dpi=dpi)  # descent is y0
    text.set_verticalalignment('bottom')
    extents = text.get_window_extent(renderer=renderer, dpi=dpi)
    fig.set_size_inches(extents.width/dpi, extents.height/dpi)
'''

def get_renderer(fig):
    if hasattr(fig.canvas, "get_renderer"):
        return fig.canvas.get_renderer()
    elif hasattr(fig, "_get_renderer"):
        return fig._get_renderer()

    backend = mpl.get_backend()

    raise AttributeError(
        f"Could not find a renderer for the '{backend}' backend."
    )

def render_ziamath_svg(expr: str, display: bool = False, scale: float = 1.0, fontsize: float = 11.0, fill: str=None) -> str:
    expr = _strip_math_delimiters(expr.strip())
    
    # mathstyle: str | None = None, font: str | None = None, color: str | None = None, inline: bool = False, title: str | None = None, number: str | None = None, margin: float = 1.0)
    zm.config.svg2 = False

    eqn = zm.Latex(expr, size=fontsize, inline=not display) #, font='~/.local/share/fonts/Unknown Vendor/OpenType/NewComputerModern Math/NewComputerModern_Math_Book.otf')
    svg = eqn.svg()

    print(f"Ziamath eqn {eqn.eqnumber} - size={eqn.getsize()}  y_offset={eqn.getyofst()}")  # .element .node

    # keep only the <svg>...</svg> element
    start = svg.find("<svg")
    if start != -1:
        svg = svg[start:]

    return svg

def nudge_svg_y(svg: str, dy: float) -> str:
    def repl(m):
        x = float(m.group(1))
        y = float(m.group(2)) + dy
        return f'translate({x:.3f} {y:.3f})'
    return re.sub(r'translate\(([-\d.]+)\s+([-\d.]+)\)', repl, svg, count=1)

def render_math_svg_node(expr: str, display: bool = False, scale: float = 1.0, fontsize: float = 11.0, fill: str=None) -> str:
    expr = _strip_math_delimiters(expr.strip())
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

r'''
    buf = io.StringIO()
    canvas.print_svg(buf)
    plt.close(fig)

    svg = buf.getvalue()
    start = svg.find("<svg")
    if start != -1:
        svg = svg[start:]

    # move content down if it's sitting too high
    #svg = nudge_svg_y(svg, -bbox.y0)

    if scale != 1.0:
        svg = re.sub(
            r'(<svg[^>]*)(>)',
            lambda m: m.group(1) + f' transform="scale({scale})"' + m.group(2),
            svg,
            count=1,
        )

    if display:
        return f'<div class="math block">{svg}</div>'

    # Convert descent in px to em-ish shift relative to fontsize.
    # Negative moves the inline box downward so the baseline lines up.
    #valign_em = -(descent_px / dpi) * (72.0 / fontsize)
    #valign_em = -(bbox.y0 / dpi) * (dpi / fontsize)
    valign = -(bbox.y0 + 1) / fontsize #+ 1 

    print(f"\nRendering math SVG '{expr}'  inline={not display}  bbox={bbox}  valign={valign})\n")

    return (
        f'<span class="math inline" '
        f'style="display:inline-block; vertical-align:{valign:.6f}px; line-height:0;">'
        f'{svg}'
        f'</span>'
    )
'''

r"""
def replace_math_nodes_with_svg(html: str) -> str:
    # Match \(...\), \[...\], or $...$
    pattern = re.compile(
        r'\\\((.+?)\\\)|\\\[(.+?)\\\]|\$(.+?)\$',
        re.DOTALL
    )

    def repl(m):
        inline = m.group(1) is not None or m.group(3) is not None
        expr = m.group(1) or m.group(2) or m.group(3)
        expr = expr.strip()

        display = m.group(2) is not None
        scale = 1.0 #1.15 if inline else 1.0

        svg = render_math_to_svg_fragment(expr, display=display, scale=scale)
        cls = "math-svg display" if display else "math-svg inline"
        tag = "div" if display else "span"
        return f'<{tag} class="math {"block" if display else "inline"}">{svg}</{tag}>'

    return pattern.sub(repl, html)
"""

def replace_math_nodes_with_svg(html: str) -> str:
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
        expr = expr.strip()

        return render_math_svg_node(expr, display=display, fontsize=11, scale=1.0)

    return pattern.sub(repl, html)

    
log = logging.getLogger('ion.markdown')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("markdown_files", nargs="+")
    ap.add_argument("-o", "--output-dir", default="dist")
    ap.add_argument("--title", default="Document")
    ap.add_argument("--html-name", default="document.html")
    ap.add_argument("--pdf-name", default="document.pdf")
    ap.add_argument("--copy-assets", action="store_true", default=True)
    args = ap.parse_args()

    out_dir = Path(args.output_dir)
    asset_dir = out_dir / "assets"
    out_dir.mkdir(parents=True, exist_ok=True)
    asset_dir.mkdir(parents=True, exist_ok=True)

    md = make_markdown_it()
    used_slugs: dict[str, int] = {}
    headings: list[Heading] = []
    docs: list[DocFile] = []
    file_map: dict[str, str] = {}

    for idx, file_name in enumerate(args.markdown_files):
        path = Path(file_name).resolve()
        raw = path.read_text(encoding="utf-8")
        meta, body = parse_front_matter(raw)

        title = meta.get("title") or path.stem
        docs.append(DocFile(path=path, title=title, body_md=body, meta=meta))
        file_map[path.name] = f"f{idx}"

    body_parts = []
    for idx, doc in enumerate(docs):
        part = render_markdown_file(doc, md, idx, used_slugs, headings)
        part = part.replace('href="', 'href="')  # placeholder for any future normalization
        body_parts.append(part)

    body_html = "\n".join(body_parts)
    nav_html = build_nav(headings)
    toc_html = build_pdf_toc(headings)
    web_html = build_web_page(args.title, nav_html, toc_html + body_html)
    min_html = build_web_html_min(args.title, nav_html, body_html)
    pdf_html = build_pdf_html(args.title, nav_html, body_html, styles=build_pdf_styles())

    def write_text(text, filename):
        path = out_dir / filename
        path.write_text(text, encoding="utf-8")
        print(f"Wrote: {path}")
        return path

    outputs = [
        write_text(web_html, args.html_name),
        write_text(min_html, f'min_{args.html_name}'),
        write_text(pdf_html, f'{args.pdf_name}.html'),
        out_dir / args.pdf_name
    ]

    HTML(string=pdf_html, base_url=str(out_dir.resolve())).write_pdf(
        str(outputs[-1]),
        #stylesheets=[build_pdf_styles()],
    )

    print(f"Wrote: {pformat(outputs)}")


if __name__ == "__main__":
    main()
