#!/usr/bin/env python3
import re

from html import escape
from urllib.parse import urlparse


def escape_url(url: str) -> str:
    return escape(url)

def is_external_url(url: str) -> bool:
    if not url:
        return False
    p = urlparse(url)
    return p.scheme in ('http', 'https')

def external_link_targets(html: str) -> str:
    def repl(m: re.Match) -> str:
        attrs = m.group(1)
        href_m = re.search(r'href="([^"]+)"', attrs)
        if not href_m:
            return m.group(0)
        href = href_m.group(1)
        if is_external_url(href) and "target=" not in attrs:
            attrs = attrs.rstrip() + ' target="_blank" rel="noopener noreferrer"'
        return f"<a{attrs}>"

    return re.sub(r"<a([^>]*)>", repl, html)

def slugify(text: str, used: dict[str, int] = None) -> str:
    slug = text.strip().lower()
    slug = re.sub(r"[^\w\s-]", '', slug)
    slug = re.sub(r"[\s_-]+", '-', slug)
    slug = slug.strip('-') or 'section'

    if used is None:
        return slug

    n = used.get(slug, 0)
    used[slug] = n + 1
    return slug if n == 0 else f"{slug}-{n+1}"


__all__ = ['escape_url', 'is_external_url', 'external_link_targets', 'slugify']
