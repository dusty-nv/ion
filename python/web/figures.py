#!/usr/bin/env python3
import re
import shutil

from ion import logging
from pathlib import Path

from .url import is_external_url
from .matplot import config_matplotlib


def config_markdown_figures(md): # MarkdownIt
    """
    Enable markdown-it with some custom extensions for generating
    image figure captions, inline footnotes, and math rendering.
    """
    md.use(figure_caption_plugin)
    install_inline_footnotes(md)

    md.renderer.rules['math_inline'] = render_math_inline
    md.renderer.rules['math_block'] = render_math_block

    config_matplotlib()
    return md


def figure_caption_plugin(md): 
    default_image = md.renderer.rules['image']

    def figure_size(tokens, default='md'):
        for tok in tokens:
            if tok.tag == 'img':
                return tok.attrs.get('fig_size', tok.attrs.get('fig-size', default))
        return default

    def image_renderer(tokens, idx, options, env):
        token = tokens[idx]

        # No alt => normal image
        if not token.children:
            return default_image(tokens, idx, options, env)

        # Render the normal <img ...> with attrs preserved
        fig_size = figure_size(tokens)
        img_html = default_image(tokens, idx, options, env)

        # Render caption from inline markdown inside the alt text
        caption_html = md.renderer.renderInline(token.children, options, env)

        return (
            f'<figure class="figure-{fig_size}">'
            f"{img_html}"
            f"<figcaption>{caption_html}</figcaption>"
            f"</figure>"
        )

    md.renderer.rules['image'] = image_renderer
    return md


def install_inline_footnotes(md):
    def footnote_reference_open(tokens, idx, options, env):
        label = tokens[idx].meta.get('label', str(env.setdefault('_footnote_n', 0) + 1))

        if not env.get('_footnotes_opened'):
            env['_footnotes_opened'] = True
            env['_footnote_n'] = 0
            return (
                '<section class="footnotes">\n'
                '<ol class="footnotes-list">\n'
                f'<li class="footnote-item" id="fn{label}">'
            )

        return f'<li class="footnote-item" id="fn{label}">'

    def footnote_reference_close(tokens, idx, options, env):
        out = '</li>\n'
        next_type = tokens[idx + 1].type if idx + 1 < len(tokens) else None

        if next_type != 'footnote_reference_open':
            out += '</ol>\n</section>\n'
            env['_footnotes_opened'] = False

        return out

    md.renderer.rules['footnote_reference_open'] = footnote_reference_open
    md.renderer.rules['footnote_reference_close'] = footnote_reference_close
    md.renderer.rules['footnote_anchor'] = lambda tokens, idx, options, env: ''

    return md
    

def render_math_inline(tokens, idx, options, env):
    return f"\\({tokens[idx].content}\\)"

def render_math_block(tokens, idx, options, env):
    return f"\\[{tokens[idx].content}\\]"

def copy_asset(src: str | Path, asset_dir: str | Path) -> str:
    src = Path(src)
    asset_dir = Path(asset_dir)
    asset_dir.mkdir(parents=True, exist_ok=True)
    dst = asset_dir / src.name
    if src.resolve() != dst.resolve():
        log.debug(f"Copying {str(src)} 🡪  {str(dst)}")
        shutil.copy2(src, dst)
    return dst.name

def copy_image_assets(html_text: str, src_file: str | Path, asset_dir: str | Path) -> str:
    def repl(m: re.Match) -> str:
        attrs = m.group(1)
        src_m = re.search(r'src="([^"]+)"', attrs)
        if not src_m:
            return m.group(0)
        src = src_m.group(1)

        if is_external_url(src) or src.startswith('data:'):
            return m.group(0)

        img_path = (Path(src_file).parent / src).resolve()
        if not img_path.exists():
            return m.group(0)

        new_name = copy_asset(img_path, asset_dir)
        attrs = attrs.replace(f'src="{src}"', f'src="assets/{new_name}"')
        return f"<img{attrs}>"

    return re.sub(r"<img([^>]*)>", repl, html_text)


log = logging.getLogger('ion.web.markdown')

__all__ = ['config_markdown_figures', 'copy_image_assets']
