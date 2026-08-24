#!/usr/bin/env python3
import re

from pathlib import Path
from jsonargparse import CLI


def build_icons_urls(input_dir: Path, output_file: Path):
    """
    For every SVG in a directory, generate this pattern for CSS:

        --icon-{name}: url("{{ BOOTSTRAP_ICONS }}/{name}.svg")

    BOOTSTRAP_ICONS is the base URL to a CDN that gets templated later.
    """
    lines = []

    for svg in sorted(input_dir.glob("*.svg")):
        name = svg.stem.replace("_", "-")
        lines.append(f'  --icon-{name}: url("{{{{ BOOTSTRAP_ICONS }}}}/{svg.name}");')

    output_file.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {len(lines)} lines to {output_file}")


def build_icon_codepoints(input_css: Path, output_codepoints: Path):
    """
    For every icon in the Bootstrap Icons WOFF2 font defined in bootstrap-icons.css,
    extract the codepoint (e.g. "\F7A8" for 4-circle-fill.svg) and construct a CSS
    file of the variables, so they can later be referenced when using the icons font.
    """
    css = input_css.read_text(encoding="utf-8")

    # Matches rules like:
    # .bi-4-circle-fill::before { content: "\F7A8"; }
    pattern = re.compile(
        r'\.bi-([a-z0-9-]+)::before\s*\{\s*content:\s*"([^"]+)";\s*\}',
        re.IGNORECASE,
    )

    lines = [] #[":root {"]

    for name, codepoint in pattern.findall(css):
        lines.append(f'  --icon-{name}: "{codepoint.lower()}";')

    #lines.append("}")

    Path(output_codepoints).write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {len(lines)} lines to {output_codepoints}")


def main(icons_css: Path=None, icons_dir: Path=None, output_codepoints: Path=None, output_urls: Path=None):
    if icons_css and output_codepoints:
        build_icon_codepoints(icons_css, output_codepoints)

    if icons_dir and output_urls:
        build_icon_urls(icons_dir, output_urls)


if __name__ == "__main__":
    CLI(main)