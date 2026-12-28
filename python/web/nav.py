#!/usr/bin/env python3
import re

from pathlib import Path
from .url import slugify
from html import escape as escape_html
from ion import logging, pformat, NamedDict, String

HEADING_RE = re.compile(r'<h([1-6])([^>]*)>(.*?)</h\1>', re.S)
SKIP_BLOCK_RE = re.compile(r'(<(pre|code|script|style)\b.*?>.*?</\2>)', re.S | re.I)


def extract_headings(tokens, headings: list[dict]=None, slugs: dict[str, int]=None, index: int=0) -> dict:
    """
    Extract section headings from a parsed markdown-it token stream,
    assign them unique IDs and insert them into the list of headings.
    """
    headings = headings or []
    slugs = slugs or {}
    order = 0
        
    for i, tok in enumerate(tokens):
        if tok.type != 'heading_open':
            continue

        if i + 1 < len(tokens) and tokens[i + 1].type == 'inline':
            inline = tokens[i + 1]
        else: # if not inline
            continue 

        id = tok.meta.get('id', None)
        short = tok.meta.get('short_title', tok.meta.get('short-title', None))
        title = inline.content.strip()
        nav_level = int(tok.meta.get('nav_level', tok.meta.get('nav-level', tok.tag[1])))
        level = int(tok.meta.get('level', nav_level)) 
        slug = id or slugify(short or title, used=slugs)
        anchor = id or file_anchor(index, slug)
        classes = tok.meta.get('class', tok.meta.get('classes', None))
        #toc = tok.meta.get('toc', 'on')

        if classes: tok.attrSet('class', classes)
        #if not String.parse_bool(toc, True): continue

        tok.attrSet('id', anchor)
        
        headings.append(NamedDict(level=level, nav_level=nav_level,  
            classes=classes, title=title, short_title=short,
            slug=slug, file_index=index, order=order, anchor=anchor))

        order += 1

    return headings

def find_heading(headings: list[dict], id: str) -> dict:
    for heading in headings:
        if heading['anchor'] == id:
            return heading
    raise RuntimeError(f"Could not find heading with id='{id}'")

def build_nav(headings: list[NamedDict]) -> str:
    if not headings:
        return ""

    # Expect each heading dict to have:
    #   level: int
    #   anchor: str
    #   title: str
    #   short_title: optional str
    #
    # This version assumes levels are real heading levels (h2/h3/etc).
    # It normalizes them so the first heading becomes level 1.

    min_level = min(h["nav_level"] for h in headings)
    norm = []
    for h in headings:
        norm.append({
            **h,
            "nav_level": h["nav_level"] - min_level + 1,
        })

    def render(items, start_index=0):
        out = ['<ul class="doc-nav-list">']
        i = start_index

        while i < len(items):
            h = items[i]
            level = h["nav_level"]
            title = escape_html(h.get("short_title") or h["title"])
            anchor = escape_html(h["anchor"])

            # Find children: all immediately following headings with greater level
            children = []
            j = i + 1
            while j < len(items) and items[j]["nav_level"] > level:
                children.append(items[j])
                j += 1

            out.append('<li class="doc-nav-item">')

            if children:
                collapse_id = f"toc-{anchor}"
                out.append(
                    f'''
<button
  class="doc-nav-toggle"
  type="button"
  data-bs-toggle="collapse"
  data-bs-target="#{collapse_id}"
  aria-expanded="false"
  aria-controls="{collapse_id}"
>
  <span class="doc-nav-chevron" aria-hidden="true"></span>
  <a class="doc-nav-parent-link" href="#{anchor}"><span class="doc-nav-text">{title}</span></a>
</button>
<div class="collapse doc-nav-children" id="{collapse_id}">
  {render(children, 0)}
</div>
'''
                )
            else:
                out.append(
                    f'''
<a class="doc-nav-link" href="#{anchor}">
  <span class="doc-nav-bullet" aria-hidden="true"></span>
  <span class="doc-nav-text">{title}</span>
</a>
'''
                )

            out.append("</li>")
            i = j if children else i + 1

        out.append("</ul>")
        return "\n".join(out)

    return (
        '<nav class="doc-nav" aria-label="Table of contents">\n'
        '  <div class="doc-nav-title">Contents</div>\n'
        f'  {render(norm)}\n'
        '</nav>'
    )

"""
def build_nav(headings: list[dict]) -> str:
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
            f'<li><a href="#{escape_html(h.anchor)}">{escape_html(h.short_title or h.title)}</a></li>'
        )

    while prev_level > 0:
        out.append('</ul>')
        prev_level -= 1

    out.append('</nav>')
    return '\n'.join(out)
"""

def build_toc(headings: list[dict]) -> str:
    rows = ['<section class="toc-page">', '<h1>Contents</h1>', '<div class="toc-list">']
    for h in headings:
        indent = (h.level - 1) * 16
        rows.append(
            f'<div class="toc-item level-{h.level}" style="padding-left:{indent}px">'
            f'<a href="#{escape_html(h.anchor)}">{escape_html(h.short_title or h.title)}</a>'
            f'</div>'
        )
    rows.append("</div></section>")
    return '\n'.join(rows)

def wrap_sections(html: str, headings: list[dict]) -> str:
    out = []
    pos = 0
    stack = []

    for skip in SKIP_BLOCK_RE.finditer(html):
        chunk_start, chunk_end = skip.start(), skip.end()
        chunk = html[pos:chunk_start]

        out.append(wrap_heading_region(chunk, stack, headings))
        out.append(skip.group(1))

        pos = chunk_end

    out.append(wrap_heading_region(html[pos:], stack, headings))

    while stack:
        out.append('</section>')
        stack.pop()

    return "".join(out)

def wrap_heading_region(text: str, stack: list[int], headings: list[dict]) -> str:
    out = []
    pos = 0

    for m in HEADING_RE.finditer(text):
        try:
            id = m.group(0).split('id="')[1].split('"')[0]
            heading = find_heading(headings, id)
        except Exception as err:
            raise RuntimeError(f"{err}\nHeading HTML: {m.group(0)}")

        if heading['level'] != heading['nav_level']:
            level = heading['level']
        else:
            level = int(m.group(1))

        out.append(text[pos:m.start()])

        log.info(f"LEVEL {level} {m.group(0)} {m.group(1)} {text[pos:m.start()]}")

        while stack and stack[-1] >= level:
            out.append('</section>')
            stack.pop()

        out.append(f'<section class="section level-{level}">')
        out.append(m.group(0))
        stack.append(level)

        pos = m.end()

    out.append(text[pos:])
    return "".join(out)

def fix_internal_heading_links(html: str, file_map: dict[str, str]) -> str:
    def repl(m: re.Match) -> str:
        href = m.group(1)
        if href.startswith("#"):
            return m.group(0)
        if "#" in href:
            path, frag = href.split("#", 1)
            if path in file_map:
                return f'href="#{file_map[path]}-{frag}"'
        return m.group(0)

    return re.sub(r'href="([^"]+)"', lambda m: repl(m), html)

def file_anchor(file_index: int, slug: str) -> str:
    return slug if not file_index else f"f{file_index}-{slug}"


log = logging.getLogger('ion.web.markdown')

__all__ = ['build_nav', 'build_toc', 'extract_headings', 'wrap_sections']
