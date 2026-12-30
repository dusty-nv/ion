#!/usr/bin/env python3
import os
import re
import yaml

from pathlib import Path
from weasyprint import HTML, CSS
from markdown_it import MarkdownIt
from markdown_it.token import Token
from markdown_it.rules_core import StateCore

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

from pygments import highlight
from pygments.lexers import get_lexer_by_name, TextLexer
from pygments.formatters import HtmlFormatter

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
        'html': True, 'linkify': True, 'alerts': True,
        'typographer': True, 'highlight': code_highlighter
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

    # custom markdown -> div containers
    md.use(container_plugin, name='image-grid')
    md.use(container_plugin, name='image-grid-2')
    md.use(container_plugin, name='image-grid-3')
    md.use(container_plugin, name='image-grid-4')

    md.use(container_plugin, name='subhead')

    # plugins that reshape inline elements
    md.use(attrs_plugin)
    md.use(heading_postfix_meta_plugin)

    # custom renderer overrides last
    config_markdown_figures(md)

    # dump config for sanity
    log.debug(f"markdown-it configuration:\n\n{pformat(dump_markdown_config(md))}\n")
    return md

def render_markdown(input: str | Path, md: MarkdownIt = None, env: dict = None, 
                    index: int=0, slugs: dict[str, int] = None, headings: list[dict] = None):
    """
    Load & render a Markdown file to HTML, returning a dictionary containing 
    metadata along with the rendered HTML and navigation + TOC structure.
    """
    md = config_markdown() if not md else md
    doc = load_markdown(input)
    tokens = md.parse(doc.body, env)
    headings = extract_headings(tokens, headings, slugs, index)

    if headings and not doc.title:
        doc.title = headings[0].title

    html = md.renderer.render(tokens, md.options, env)
    html = external_link_targets(html)
    html = copy_image_assets(html, doc.path, Path('dist') / 'assets')
    html = wrap_sections(html, headings)
    html = html.replace('<table>', '<div class="table-responsive"><table class="table table-sm table-bordered">')
    html = html.replace('</table>', '</table></div>')
    html = f'<article class="doc-file" data-source="{escape_url(Path(doc.path).name)}">{html}</article>'

    nav = build_nav(headings)
    toc = build_toc(headings)
    css = '' #highlight_css()

    return NamedDict(doc=doc, headings=headings, body=html, nav=nav, toc=toc, css=css)

def load_markdown(path: str | Path):
    rpath = Path(path).resolve()
    raw = rpath.read_text(encoding='utf-8')
    meta, body = parse_front_matter(raw)
    name = meta.get('name', rpath.stem)
    title = meta.get('title', None)
    doc = NamedDict(path=str(path), name=name, title=title, body=body, meta=meta)

    log.info(f"Loaded markdown:  {path}\n\n{pformat(filter_dict(doc, exclude='body'))}\n")
    return doc

def dump_markdown_config(md):
    config = {
        'extensions': {
            'core': [r for r in md.core.ruler.get_active_rules()],
            'block': [r for r in md.block.ruler.get_active_rules()],
            'inline': [r for r in md.inline.ruler.get_active_rules()],
            'inline2': [r for r in md.inline.ruler2.get_active_rules()],
        },
        'rules': md.get_all_rules(),
        'plugins': [],
    }

    # Best-effort plugin names from registered ruler/render rule callables.
    seen = set()
    for ruler in (md.core.ruler, md.block.ruler, md.inline.ruler, md.inline.ruler2):
        for rule in getattr(ruler, '__rules__', []):
            fn = getattr(rule, 'fn', None)
            if callable(fn):
                mod = getattr(fn, '__module__', None)
                name = getattr(fn, '__name__', None)
                if mod and mod not in seen:
                    seen.add(mod)
                    config['plugins'].append(mod) #{'module': mod, 'name': name})

    # render rules may also come from plugins
    for name, fn in getattr(md.renderer, 'rules', {}).items():
        if callable(fn):
            mod = getattr(fn, '__module__', None)
            if mod and mod not in seen:
                seen.add(mod)
                config['plugins'].append(f'{mod}.{getattr(fn, '__name__', '')}()') 
                #({'module': mod, 'name': getattr(fn, '__name__', None)})

    return config

def heading_postfix_meta_plugin(md: MarkdownIt):
    SHORT_ATTR_RE = re.compile(r"\{([^}]*)\}\s*$")
    PAIR_RE = re.compile(r'([A-Za-z_][\w-]*)\s*=\s*"([^"]*)"|([A-Za-z_][\w-]*)\s*=\s*\'([^\']*)\'|([A-Za-z_][\w-]*)\s*=\s*([^\s"\'=]+)')

    def core_rule(state):
        tokens = state.tokens
        for i, tok in enumerate(tokens):
            if tok.type != "inline" or not tok.children:
                continue

            # Find the heading_open before this inline token
            if i == 0 or tokens[i - 1].type != "heading_open":
                continue

            heading_open = tokens[i - 1]
            text = tok.content

            m = SHORT_ATTR_RE.search(text)
            if not m:
                continue

            raw_attrs = m.group(1)
            meta = heading_open.meta or {}
            heading_open.meta = meta

            for pm in PAIR_RE.finditer(raw_attrs):
                key = pm.group(1) or pm.group(3) or pm.group(5)
                val = pm.group(2) or pm.group(4) or pm.group(6)
                if key:
                    meta[key] = val
                    log.debug(f"Extracted meta-attribute {{{key}={val}}} from:  <{heading_open.tag}>{tok.content}</{heading_open.tag}>")

            # remove postfix from visible heading text
            tok.content = SHORT_ATTR_RE.sub("", tok.content).rstrip()

            for child in reversed(tok.children):
                if child.type == "text":
                    child.content = SHORT_ATTR_RE.sub("", child.content).rstrip()
                    break

    md.core.ruler.after("inline", "heading_postfix_meta", core_rule)
    return md

def parse_front_matter(text: str) -> tuple[dict, str]:
    if text.startswith('---\n'):
        m = re.match(r"^---\n(.*?)\n---\n(.*)$", text, flags=re.S)
        if m:
            meta = yaml.safe_load(m.group(1)) or {}
            return meta, m.group(2)
    return {}, text

def code_highlighter(code, lang, attrs):
    try:
        lexer = get_lexer_by_name(lang, stripall=True)
    except Exception as error:
        log.warning(f"Error retrieving lexer to highlight {lang} code:  {error}")
        lexer = TextLexer(stripall=True)
    return highlight(code, lexer, HtmlFormatter())

def highlight_css(container='.highlight', nowrap=False, **kwargs):
    return HtmlFormatter(nowrap=nowrap, **kwargs).get_style_defs(container)


log = logging.getLogger(__name__)

__all__ = ['config_markdown', 'load_markdown', 'render_markdown', 'highlight_css']
