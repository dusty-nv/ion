#!/usr/bin/env python3
import os
import re
import yaml

from pathlib import Path
from weasyprint import HTML, CSS
from markdown_it import MarkdownIt
from markdown_it.token import Token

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

from .matplot import render_math_svg
from .figures import config_markdown_figures, copy_image_assets
from .nav import build_nav, build_toc, extract_headings, wrap_sections
from .url import external_link_targets, escape_url
from ion import logging, pformat, filter_dict, NamedDict


def config_markdown() -> MarkdownIt:
    """
    Create markdown-it renderer with various extensions enabled,
    including mdit_py_plugins, custom figures, and navigation.
    """
    md = MarkdownIt('commonmark', {
        'html': True, 'linkify': True, 'typographer': True, 'alerts': True
    })

    md.enable(['table', 'linkify', 'replacements', 'smartquotes'])

    # parse/syntax plugins first
    md.use(footnote_plugin, move_to_end=False)
    md.use(tasklists_plugin)
    md.use(deflist_plugin)
    md.use(dollarmath_plugin, allow_labels=True, allow_space=True,
        allow_digits=True, double_inline=False, renderer=lambda md: None)

    # https://mdit-py-plugins.readthedocs.io
    md.use(superscript_plugin)
    md.use(sub_plugin)
    md.use(admon_plugin)
    md.use(container_plugin, name='container')

    # plugins that reshape inline elements
    md.use(attrs_plugin)

    # custom renderer overrides last
    return config_markdown_figures(md)


def render_markdown(input: str | Path, md: MarkdownIt = None, env: dict = {}, 
                    index: int=0, slugs: dict[str, int] = {}, headings: list[dict] = []):
    """
    Load & render a Markdown file to HTML, returning a dictionary containing 
    metadata along with the rendered HTML and navigation + TOC structure.
    """
    md = config_markdown() if not md else md
    doc = load_markdown(input)
    tokens = md.parse(doc.body, env)
    headings = extract_headings(tokens, headings, slugs, index)

    html = md.renderer.render(tokens, md.options, env)
    html = external_link_targets(html)
    html = copy_image_assets(html, doc.path, Path('dist') / 'assets')
    html = wrap_sections(html)
    html = html.replace('<table>', '<table class="table table-sm table-bordered">')
    html = f'<article class="doc-file" data-source="{escape_url(Path(doc.path).name)}">{html}</article>'

    nav = build_nav(headings)
    toc = build_toc(headings)

    return NamedDict(doc=doc, headings=headings, body=html, nav=nav, toc=toc)

    '''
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
    '''

def load_markdown(path: str | Path):
    rpath = Path(path).resolve()
    raw = rpath.read_text(encoding='utf-8')
    meta, body = parse_front_matter(raw)
    name = meta.get('name', rpath.stem)
    title = meta.get('title', name)
    doc = NamedDict(path=str(path), name=name, title=title, body=body, meta=meta)

    log.info(f"Loaded markdown:  {path}\n\n{pformat(filter_dict(doc, exclude='body'))}\n")
    return doc

def parse_front_matter(text: str) -> tuple[dict, str]:
    if text.startswith('---\n'):
        m = re.match(r"^---\n(.*?)\n---\n(.*)$", text, flags=re.S)
        if m:
            meta = yaml.safe_load(m.group(1)) or {}
            return meta, m.group(2)
    return {}, text


log = logging.getLogger(__name__)

__all__ = ['config_markdown', 'load_markdown', 'render_markdown']
