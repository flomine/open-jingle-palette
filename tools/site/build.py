#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds the project website (static HTML) from the Markdown documentation.

    python3 tools/site/build.py [output-folder]      (default: site)

Needs the "markdown" Python package. Nothing is published by this script: it only writes
files in the output folder. English pages are at the root, French pages under /fr/, Spanish pages under /es/ and
Brazilian Portuguese pages under /pt/.
"""
import html
import posixpath
import re
import shutil
import sys
from pathlib import Path

import markdown

ROOT = Path(__file__).resolve().parents[2]
REPO_URL = "https://github.com/flomine/open-jingle-palette"

TEXT = {
    "en": {"home": "Home", "manual": "User guide", "features": "Features", "roadmap": "Roadmap",
           "build": "Building", "download": "Download", "lang": "en", "name": "English"},
    "fr": {"home": "Accueil", "manual": "Mode d'emploi", "features": "Fonctions", "roadmap": "Feuille de route",
           "build": "Compilation", "download": "Télécharger", "lang": "fr", "name": "Français"},
    "es": {"home": "Inicio", "manual": "Guía de uso", "features": "Funciones", "roadmap": "Hoja de ruta",
           "build": "Compilación", "download": "Descargar", "lang": "es", "name": "Español"},
    "pt": {"home": "Início", "manual": "Guia de uso", "features": "Funções", "roadmap": "Roteiro",
           "build": "Compilação", "download": "Baixar", "lang": "pt-BR", "name": "Português (Brasil)"},
}
LANGS = ("en", "fr", "es", "pt")  # the order of the language links


def destination(source: str, lang: str) -> str:
    """Where the page made from `source` (a repository path, "/" separators) goes."""
    stem = source[:-3]
    if lang != "en":
        stem = stem[:-3]  # drop ".fr", ".es" or ".pt"
    if stem in ("README", "docs/manual/README"):
        stem = "index" if stem == "README" else "manual/index"
    elif stem.startswith("docs/manual/"):
        stem = "manual/" + stem[len("docs/manual/"):]
    elif stem.startswith("docs/"):
        stem = stem[len("docs/"):].lower()
    return ("" if lang == "en" else lang + "/") + stem + ".html"


def pages():
    """All the pages: {source path: (language, destination)}."""
    found = {}
    sources = [ROOT / "README.md"] + [ROOT / f"README.{code}.md" for code in LANGS[1:]]
    sources += sorted((ROOT / "docs").glob("*.md")) + sorted((ROOT / "docs" / "manual").glob("*.md"))
    sources = [path for path in sources if path.exists()]
    for path in sources:
        source = path.relative_to(ROOT).as_posix()
        lang = next((code for code in LANGS[1:] if source.endswith(f".{code}.md")), "en")
        found[source] = (lang, destination(source, lang))
    return found


def rewrite_links(body: str, source: str, dest: str, mapping: dict, assets: dict) -> str:
    here = posixpath.dirname(source)
    dest_dir = posixpath.dirname(dest)

    def fix(match):
        attribute, url, anchor = match.group(1), match.group(2), match.group(3) or ""
        if re.match(r"^[a-z][a-z0-9+.-]*:", url) or url.startswith("//") or not url:
            return match.group(0)
        target = posixpath.normpath(posixpath.join(here, url))
        if target in mapping:
            where = mapping[target][1]
        elif target in assets:
            where = assets[target]
        else:
            # Something that is not part of the site: point to the repository.
            return f'{attribute}="{REPO_URL}/blob/main/{target}{anchor}"'
        return f'{attribute}="{posixpath.relpath(where, dest_dir or ".")}{anchor}"'

    return re.sub(r'(href|src)="([^"#]*)(#[^"]*)?"', fix, body)


def navigation(lang: str, dest: str, mapping: dict) -> str:
    t = TEXT[lang]
    prefix = "../" * dest.count("/")
    base = "" if lang == "en" else lang + "/"
    items = [
        (t["home"], base + "index.html"),
        (t["manual"], base + "manual/index.html"),
        (t["features"], base + "features.html"),
        (t["roadmap"], base + "roadmap.html"),
        (t["build"], base + "building.html"),
    ]
    items.append((t["download"], base + "download.html"))
    links = "".join(f'<a href="{prefix}{href}">{html.escape(label)}</a>' for label, href in items)
    # The same page in the other languages, if there is one (the home page otherwise).
    for other_lang in LANGS:
        if other_lang == lang:
            continue
        twin = next((d for s, (l, d) in mapping.items() if l == other_lang and counterpart(d) == counterpart(dest)), None)
        if twin is None:
            twin = "index.html" if other_lang == "en" else other_lang + "/index.html"
        css = "lang first" if other_lang == next(c for c in LANGS if c != lang) else "lang"
        links += f'<a class="{css}" href="{prefix}{twin}">{TEXT[other_lang]["name"]}</a>'
    return links


def counterpart(dest: str) -> str:
    return dest[3:] if dest[:3] in ("fr/", "es/", "pt/") else dest


STYLE = """
:root{color-scheme:light dark;--bg:#fff;--fg:#1f2430;--muted:#5d6675;--line:#d9dde4;--accent:#1565c0;--code:#f1f3f6}
@media (prefers-color-scheme:dark){:root{--bg:#161a20;--fg:#e6e9ee;--muted:#9aa6b6;--line:#2e3540;--accent:#6aa9ff;--code:#222831}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.6 system-ui,-apple-system,"Segoe UI",sans-serif}
header{border-bottom:1px solid var(--line);position:sticky;top:0;background:var(--bg);z-index:1}
nav{max-width:60rem;margin:0 auto;padding:.7rem 1rem;display:flex;gap:1.1rem;flex-wrap:wrap;align-items:center}
nav a{color:var(--fg);text-decoration:none;font-weight:600}
nav a:hover{color:var(--accent)}
nav .lang{color:var(--muted);font-weight:400}
nav .lang.first{margin-left:auto}
main{max-width:60rem;margin:0 auto;padding:1rem 1rem 4rem}
a{color:var(--accent)}
img{max-width:100%;height:auto;border-radius:6px}
pre,code{background:var(--code);border-radius:4px;font-size:.92em}
code{padding:.1em .3em}
pre{padding:.8rem 1rem;overflow:auto}
pre code{padding:0;background:none}
table{border-collapse:collapse;display:block;overflow:auto}
th,td{border:1px solid var(--line);padding:.35rem .7rem;text-align:left}
blockquote{margin-left:0;padding-left:1rem;border-left:4px solid var(--line);color:var(--muted)}
h1,h2,h3{line-height:1.25}
footer{max-width:60rem;margin:0 auto;padding:1rem;border-top:1px solid var(--line);color:var(--muted);font-size:.9rem}
"""


def render(source: str, lang: str, dest: str, mapping: dict, assets: dict) -> str:
    text = (ROOT / source).read_text(encoding="utf-8")
    body = markdown.markdown(text, extensions=["tables", "fenced_code", "sane_lists", "toc"],
                             extension_configs={"toc": {"permalink": False}})
    body = rewrite_links(body, source, dest, mapping, assets)
    heading = re.search(r"<h1[^>]*>(.*?)</h1>", body, re.S)
    title = html.unescape(re.sub(r"<[^>]+>", "", heading.group(1))) if heading else "Open Jingle Palette"
    if title != "Open Jingle Palette":
        title += " – Open Jingle Palette"
    prefix = "../" * dest.count("/")
    t = TEXT[lang]
    return f"""<!doctype html>
<html lang="{t['lang']}"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{html.escape(title)}</title>
<link rel="stylesheet" href="{prefix}style.css"></head>
<body><header><nav>{navigation(lang, dest, mapping)}</nav></header>
<main>
{body}
</main>
<footer>Open Jingle Palette · GPL-3.0-or-later · <a href="{REPO_URL}">{REPO_URL.split('//')[1]}</a></footer>
</body></html>
"""


def main() -> int:
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "site")
    if not out.is_absolute():
        out = ROOT / out
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)

    mapping = pages()
    # Images and other files the pages point to.
    assets = {}
    for image in (ROOT / "docs" / "images").glob("*.png"):
        assets[image.relative_to(ROOT).as_posix()] = image.relative_to(ROOT / "docs").as_posix()
    for image in (ROOT / "docs" / "manual" / "images").rglob("*"):
        if image.is_file():
            relative = image.relative_to(ROOT).as_posix()
            assets[relative] = relative[len("docs/"):]
    for source, where in assets.items():
        target = out / where
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / source, target)

    for source, (lang, dest) in mapping.items():
        target = out / dest
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(render(source, lang, dest, mapping, assets), encoding="utf-8")
    # Files copied as they are to the root of the site (search engine verification, robots.txt…).
    static = Path(__file__).resolve().parent / "static"
    for path in sorted(static.glob("*")) if static.is_dir() else []:
        shutil.copyfile(path, out / path.name)
    (out / "style.css").write_text(STYLE.strip() + "\n", encoding="utf-8")
    (out / ".nojekyll").write_text("", encoding="utf-8")

    print(f"{len(mapping)} pages and {len(assets)} files written to {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
