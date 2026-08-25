#!/usr/bin/env python3
""" Searches for fonts (TTF, OTF, WOFF2) and outputs @font-face manifest in CSS """
from pathlib import Path
from collections import defaultdict
from jsonargparse import CLI
from fontTools.ttLib import TTFont


EXT_FORMATS = {
    ".otf": "opentype",
    ".ttf": "truetype",
    ".woff2": "woff2",
}

def name_record(font, name_id, prefer_windows=True):
    records = font["name"].names
    candidates = [r for r in records if r.nameID == name_id]
    if prefer_windows:
        candidates.sort(key=lambda r: (r.platformID != 3, r.langID != 0x409))
    for rec in candidates:
        try:
            text = rec.toUnicode().strip()
            if text:
                return text
        except Exception:
            pass
    return ""

def get_family_name(font):
    return name_record(font, 16) or name_record(font, 1) or "Unknown Font"

def get_subfamily_name(font):
    return name_record(font, 17) or name_record(font, 2) or ""

def get_weight(font):
    if "OS/2" in font:
        w = getattr(font["OS/2"], "usWeightClass", 400) or 400
        return int(max(100, min(900, w)))
    return 400

def get_style(font):
    italic = False
    if "OS/2" in font:
        fs = int(getattr(font["OS/2"], "fsSelection", 0) or 0)
        italic = bool(fs & 0x01)
    if "post" in font:
        italic = italic or (getattr(font["post"], "italicAngle", 0) not in (0, 0.0))
    return "italic" if italic else "normal"

def get_stretch(font):
    # OS/2 usWidthClass: 1..9, where 5 is normal
    mapping = {
        1: "ultra-condensed",
        2: "extra-condensed",
        3: "condensed",
        4: "semi-condensed",
        5: "normal",
        6: "semi-expanded",
        7: "expanded",
        8: "extra-expanded",
        9: "ultra-expanded",
    }
    if "OS/2" in font:
        w = getattr(font["OS/2"], "usWidthClass", 5) or 5
        return mapping.get(int(w), "normal")
    return "normal"

def normalize_family(family, subfamily):
    # If typographic family already includes style info, keep it.
    # Otherwise just use family name.
    return family.strip()

def collect_fonts(root: Path):
    files = sorted(
        p for p in root.rglob("*")
        if p.is_file() and p.suffix.lower() in EXT_FORMATS
    )

    faces = []
    for path in files:
        try:
            with TTFont(str(path), lazy=True) as font:
                family = normalize_family(get_family_name(font), get_subfamily_name(font))
                subfamily = get_subfamily_name(font)
                weight = get_weight(font)
                style = get_style(font)
                stretch = get_stretch(font)
                fmt = EXT_FORMATS[path.suffix.lower()]
                rel_url = path.relative_to(root).as_posix()

                faces.append({
                    "family": family,
                    "subfamily": subfamily,
                    "weight": weight,
                    "style": style,
                    "stretch": stretch,
                    "format": fmt,
                    "url": rel_url,
                    "path": path,
                })
        except Exception:
            continue

    return faces

def dedupe_faces(faces):
    seen = set()
    out = []
    for face in faces:
        key = (face["family"], face["weight"], face["style"], face["stretch"], face["url"])
        if key in seen:
            continue
        seen.add(key)
        out.append(face)
    return out

def generate_css(font_dir: str, output: str="", url_prefix: str="") -> str:
    root = Path(font_dir).expanduser().resolve()
    faces = dedupe_faces(collect_fonts(root))
    faces.sort(key=lambda f: (f["family"].lower(), f["weight"], f["style"], f["stretch"], f["url"].lower()))

    blocks = []
    current_family = None

    for face in faces:
        # Helpful comment showing the source file and original subfamily
        comment = f'/* {face["path"].relative_to(root).as_posix()}'
        if face["subfamily"]:
            comment += f' — {face["subfamily"]}'
        comment += " */"

        url = Path(url_prefix) / face['url'] if url_prefix else face['url']

        blocks.append(
f'''{comment}
@font-face {{
  font-family: "{face["family"]}";
  src: url("{url}") format("{face["format"]}");
  font-style: {face["style"]};
  font-weight: {face["weight"]};
  font-stretch: {face["stretch"]};
}}'''
        )

    css = "\n\n".join(blocks) + ("\n" if blocks else "")

    print(css, end="")

    if output:
        Path(output).expanduser().write_text(css, encoding="utf-8")
        print(f"\nSaved {len(blocks)} font-face specs to CSS:  {output}")

    return css

if __name__ == "__main__":
    CLI(generate_css)