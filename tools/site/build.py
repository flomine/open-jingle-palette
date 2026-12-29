#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds the project website (static HTML) from the Markdown documentation.

    python3 tools/site/build.py [output-folder]      (default: site)

Needs the "markdown" Python package, and "pillow" to turn the pictures into WebP (without it
they are copied as they are). The list of files of the latest release is read from the public
GitHub API; if it cannot be reached the site is still built. Nothing is published by this
script: it only writes files in the output folder. English pages are at the root, French
pages under /fr/, Spanish pages under /es/ and Brazilian Portuguese pages under /pt/.
"""
import html
import json
import posixpath
import re
import shutil
import sys
from pathlib import Path

import markdown
from markdown.extensions.toc import slugify_unicode

sys.path.insert(0, str(Path(__file__).resolve().parent))
import releases  # noqa: E402
import roadmap  # noqa: E402
from strings import LANGS, OS_NAMES, TEXT, UI_LANGUAGES  # noqa: E402

try:
    from PIL import Image
except ImportError:  # the pictures are then copied as they are
    Image = None

ROOT = Path(__file__).resolve().parents[2]
TOOL = Path(__file__).resolve().parent
REPO_URL = "https://github.com/flomine/open-jingle-palette"
SITE_URL = "https://flomine.github.io/open-jingle-palette/"
CHANNEL_URL = "https://www.youtube.com/@open-jingle-palette"
# The presentation video, by language of the page; English for the others.
VIDEOS = {"en": "https://www.youtube.com/watch?v=hsqFhr2NUrU", "fr": "https://www.youtube.com/watch?v=YjkDgc5N-dk"}
KEEP_AS_PNG = {"docs/images/social-preview.png"}  # pictures that other sites fetch: they want a PNG


# ---------------------------------------------------------------------------
# Pages and links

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
    # Languages with only a home page and a download page (the guide stays in English).
    for code in LANGS[1:]:
        if TEXT[code].get("partial"):
            found[f"virtual:home.{code}"] = (code, f"{code}/index.html")
            found[f"virtual:download.{code}"] = (code, f"{code}/download.html")
    return found


def counterpart(dest: str) -> str:
    """The destination without its language folder: what the translations of a page share."""
    return dest[3:] if dest[:3] in tuple(f"{code}/" for code in LANGS[1:]) else dest


def twins(dest: str, mapping: dict) -> dict:
    """{language: destination} of the same page in every language that has it."""
    shared = counterpart(dest)
    return {lang: d for _, (lang, d) in mapping.items() if counterpart(d) == shared}


def page_url(dest: str) -> str:
    return SITE_URL + (dest[: -len("index.html")] if dest.endswith("index.html") else dest)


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
            where = assets[target][0]
        else:
            # Something that is not part of the site: point to the repository.
            return f'{attribute}="{REPO_URL}/blob/main/{target}{anchor}"'
        return f'{attribute}="{posixpath.relpath(where, dest_dir or ".")}{anchor}"'

    return re.sub(r'(href|src)="([^"#]*)(#[^"]*)?"', fix, body)


def size_images(body: str, dest: str, sizes: dict) -> str:
    """Gives the pictures their size (no jump while the page loads) and loads them lazily,
    except the first one, which is usually in view at once."""
    dest_dir = posixpath.dirname(dest)
    first = [True]

    def fix(match):
        before, src, after = match.group(1), match.group(2), match.group(3)
        known = sizes.get(posixpath.normpath(posixpath.join(dest_dir, src)))
        if known is None or "width=" in before + after:
            return match.group(0)
        lazy = "" if first[0] else ' loading="lazy"'
        first[0] = False
        return f'<img {before}src="{src}" width="{known[0]}" height="{known[1]}"{lazy} decoding="async"{after}>'

    return re.sub(r'<img ([^>]*?)src="([^":]+)"([^>]*?)\s*/?>', fix, body)


def drop_language_links(body: str) -> str:
    """Removes the "English | Français | …" links at the top of a page: the header has a language
    menu. What follows them on the same line (contents, previous, next) stays."""
    match = re.search(r"</h1>\s*<p>(.*?)</p>", body, re.S)
    if not match or "Français" not in match.group(1) or "Português" not in match.group(1):
        return body
    rest = re.sub(r"^.*?Português \(Brasil\)(?:</a>)?(?:\s*·\s*)?", "", match.group(1), count=1, flags=re.S).strip()
    replacement = f"<p>{rest}</p>" if rest else ""
    return body[:match.start()] + "</h1>\n" + replacement + body[match.end():]


# ---------------------------------------------------------------------------
# Pictures

def prepare_assets(out: Path):
    """Copies the pictures to the site, as WebP when possible.
    Returns ({repository path: (site path, (width, height))}, {site path: (width, height)})."""
    assets = {}
    sources = list((ROOT / "docs" / "images").glob("*.png"))
    sources += list((ROOT / "docs" / "images").glob("*.mp4"))
    sources += [p for p in (ROOT / "docs" / "manual" / "images").rglob("*") if p.is_file()]
    for image in sources:
        relative = image.relative_to(ROOT).as_posix()
        where = relative[len("docs/"):]
        size = None
        webp = Image is not None and image.suffix.lower() == ".png" and relative not in KEEP_AS_PNG
        if webp:
            where = where[: -len(".png")] + ".webp"
        target = out / where
        target.parent.mkdir(parents=True, exist_ok=True)
        if Image is not None and image.suffix.lower() == ".png":
            with Image.open(image) as picture:
                size = picture.size
                if webp:
                    picture.save(target, "WEBP", quality=90, method=6)
                else:
                    shutil.copyfile(image, target)
        else:
            shutil.copyfile(image, target)
        assets[relative] = (where, size)
    sizes = {where: size for where, size in assets.values() if size}
    return assets, sizes


# ---------------------------------------------------------------------------
# Page pieces

def plain(fragment: str) -> str:
    return re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", fragment))).strip()


def describe(body: str, fallback: str) -> str:
    """The first real paragraph of a page, cut to the length search engines show."""
    for paragraph in re.findall(r"<p>(.*?)</p>", body, re.S):
        text = plain(paragraph)
        if len(text) > 60 and "Français" not in text and "Español" not in text:
            return text if len(text) <= 160 else text[:157].rsplit(" ", 1)[0] + "…"
    return fallback


def toc_html(tokens) -> str:
    """The table of contents of a page (levels 2 and 3), or "" when it is too short to be useful."""
    top = tokens[0]["children"] if len(tokens) == 1 else tokens
    if len(top) < 3:
        return ""

    def items(nodes, depth):
        if not nodes:
            return ""
        entries = ""
        for node in nodes:
            below = items(node["children"], depth + 1) if depth < 2 else ""
            entries += f'<li><a href="#{node["id"]}">{html.escape(html.unescape(node["name"]))}</a>{below}</li>'
        return f"<ul>{entries}</ul>"

    return items(top, 1)


def search_entries(body: str, dest: str, title: str) -> list:
    """The sections of a page for the search of the guide."""
    heads = list(re.finditer(r'<h([123])[^>]*\bid="([^"]*)"[^>]*>(.*?)</h\1>', body, re.S))
    entries = []
    for number, head in enumerate(heads):
        end = heads[number + 1].start() if number + 1 < len(heads) else len(body)
        text = plain(body[head.end():end])[:1200]
        anchor = "" if head.group(1) == "1" else "#" + head.group(2)
        entries.append({"u": dest + anchor, "p": title, "h": plain(head.group(3)), "x": text})
    return entries


def navigation(lang: str, dest: str) -> str:
    t = TEXT[lang]
    base = "" if lang == "en" else lang + "/"
    prefix = "../" * dest.count("/")
    items = [(t["home"], "index.html"), (t["manual"], "manual/index.html"), (t["features"], "features.html"),
             (t["roadmap"], "roadmap.html"), (t["build"], "building.html"), (t["download"], "download.html")]
    links = ""
    for label, href in items:
        folder = base if has_page(lang, href) else ""
        current = ' aria-current="page"' if dest == folder + href else ""
        links += f'<a href="{prefix}{folder}{href}"{current}>{html.escape(label)}</a>'
    return links


def link_to(lang: str, dest: str, name: str) -> str:
    """The link, from the page `dest`, to the page `name` of the site in the language `lang`."""
    folder = "" if lang == "en" or not has_page(lang, name) else lang + "/"
    return "../" * dest.count("/") + folder + name


def has_page(lang: str, name: str) -> bool:
    """Whether `name` (a page of the English site) exists in `lang`; a language with only a home
    page and a download page sends the rest to the English pages."""
    return not TEXT[lang].get("partial") or name in ("index.html", "download.html")


def language_menu(lang: str, dest: str, mapping: dict) -> str:
    prefix = "../" * dest.count("/")
    same = twins(dest, mapping)
    entries = ""
    for other in LANGS:
        if other == lang:
            continue
        target = same.get(other) or ("index.html" if other == "en" else other + "/index.html")
        entries += f'<a href="{prefix}{target}" hreflang="{TEXT[other]["lang"]}" lang="{TEXT[other]["lang"]}">{TEXT[other]["name"]}</a>'
    return (f'<details class="langs"><summary aria-label="{html.escape(TEXT[lang]["language"])}">'
            f'{TEXT[lang]["name"]} ▾</summary><div>{entries}</div></details>')


def head_tags(lang: str, dest: str, title: str, description: str, mapping: dict, home: bool) -> str:
    t = TEXT[lang]
    prefix = "../" * dest.count("/")
    same = twins(dest, mapping)
    tags = [
        f"<title>{html.escape(title)}</title>",
        f'<meta name="description" content="{html.escape(description, quote=True)}">',
        f'<link rel="canonical" href="{page_url(dest)}">',
        f'<link rel="icon" href="{prefix}favicon.svg" type="image/svg+xml">',
        '<meta name="theme-color" content="#1565c0">',
    ]
    for other, target in same.items():
        tags.append(f'<link rel="alternate" hreflang="{TEXT[other]["lang"]}" href="{page_url(target)}">')
    if "en" in same:
        tags.append(f'<link rel="alternate" hreflang="x-default" href="{page_url(same["en"])}">')
    image = SITE_URL + "images/social-preview.png"
    for name, value in (("og:type", "website"), ("og:site_name", "Open Jingle Palette"),
                        ("og:title", title), ("og:description", description), ("og:url", page_url(dest)),
                        ("og:image", image), ("og:locale", t["locale"])):
        tags.append(f'<meta property="{name}" content="{html.escape(value, quote=True)}">')
    tags.append('<meta name="twitter:card" content="summary_large_image">')
    return "\n".join(tags)


def layout(lang: str, dest: str, title: str, description: str, content: str, mapping: dict,
           home: bool = False, extra_head: str = "") -> str:
    t = TEXT[lang]
    prefix = "../" * dest.count("/")
    base = "" if lang == "en" else lang + "/"
    return f"""<!doctype html>
<html lang="{t['lang']}"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
{head_tags(lang, dest, title, description, mapping, home)}
<link rel="stylesheet" href="{prefix}style.css">
{extra_head}</head>
<body><header class="top"><div class="bar">
<a class="brand" href="{prefix}{base}index.html"><img src="{prefix}favicon.svg" alt="" width="28" height="28">Open Jingle Palette</a>
<input type="checkbox" id="menu" class="menu-toggle"><label for="menu" class="burger" aria-label="{html.escape(t['menu'])}">☰</label>
<nav class="links">{navigation(lang, dest)}</nav>
<div class="tools"><div class="search"><input id="search" type="search" placeholder="{html.escape(t['search'])}" aria-label="{html.escape(t['search'])}" autocomplete="off" data-index="{prefix}search-{'en' if t.get('partial') else lang}.json" data-base="{prefix}" data-none="{html.escape(t['no_results'])}"><div id="results" class="results"></div></div>
{language_menu(lang, dest, mapping)}</div>
</div></header>
{content}
<footer>Open Jingle Palette · GPL-3.0-or-later · <a href="{REPO_URL}">{REPO_URL.split('//')[1]}</a> · <a href="{REPO_URL}/discussions">{html.escape(t['support'])}</a> · <a href="{CHANNEL_URL}">YouTube</a></footer>
<script src="{prefix}site.js" defer></script>
</body></html>
"""


def download_box(lang: str, release) -> str:
    """The files of the latest release, by system."""
    t = TEXT[lang]
    if release is None:
        return (f'<p class="release-line">{html.escape(t["offline"])}</p>'
                f'<p><a class="button primary" href="{REPO_URL}/releases/latest">{html.escape(t["all_versions"])}</a></p>')
    date = release["date"]
    line = (f'<p class="release-line"><strong>{html.escape(t["latest"])}: {release["version"]}</strong> · '
            f'{html.escape(t["released"].format(date=date))} · '
            f'<a href="{release["url"]}">{html.escape(t["release_notes"])}</a> · '
            f'<a href="{REPO_URL}/releases">{html.escape(t["all_versions"])}</a></p>')
    boxes = ""
    for system in ("windows", "linux", "macos"):
        files = [f for f in release["files"] if f["system"] == system]
        if not files:
            continue
        beta = any(f["beta"] for f in files)
        name = OS_NAMES[system] + (f" ({t['beta']})" if beta else "")
        rows = "".join(
            f'<a class="file" href="{f["url"]}"><b>{html.escape(t["kinds"][f["kind"]])}</b>'
            f'<span>{f["megabytes"]} {t["mb"]}</span></a>' for f in files)
        boxes += (f'<div class="platform" data-platform="{system}"><h3>{name}'
                  f'<span class="badge">{html.escape(t["recommended"])}</span></h3>{rows}</div>')
    return line + f'<div class="downloads">{boxes}</div>'


def downloads_data(lang: str, release) -> str:
    """For the button of the home page: the main file of each system."""
    if release is None:
        return "{}"
    t = TEXT[lang]
    best = {}
    for f in release["files"]:
        if f["system"] not in best:
            best[f["system"]] = {"url": f["url"], "os": OS_NAMES[f["system"]], "name": f["name"],
                                 "size": f'{f["megabytes"]} {t["mb"]}'}
    return json.dumps(best)


# The pictures of the four strong points: (name, shape). "feature-…" are in docs/images, the
# others are pictures of the user manual.
SHOWCASE = (("feature-effects", "wide"), ("feature-waveform", "wide"), ("tab-cues", "narrow"), ("tab-outputs", "narrow"))


def showcase_rows(t: dict, root: str, suffix: str, sizes: dict) -> str:
    """The strong points, each with its picture, on alternating sides."""
    rows = []
    for number, ((name, shape), (title, text)) in enumerate(zip(SHOWCASE, t["showcase"])):
        if name.startswith("feature-"):
            where = f"images/{name}{suffix}.webp"
        else:
            where = f"manual/images/{suffix[1:] or 'en'}/{name}.webp"
        width, height = sizes.get(where, (None, None))
        size = f' width="{width}" height="{height}"' if width else ""
        more = ""
        if number == 0:
            effects = "".join(f"<li>{html.escape(e)}</li>" for e in t["effects"])
            more = f'<ul class="chips">{effects}<li>… {html.escape(t["effects_more"])}</li></ul>'
        rows.append(f'<div class="feature {shape}"><div><h3>{html.escape(title)}</h3><p>{html.escape(text)}</p>{more}</div>'
                    f'<div class="shot"><img src="{root}{where}" alt="{html.escape(title, quote=True)}"{size} loading="lazy"></div></div>')
    return "".join(rows)


def render_home(lang: str, dest: str, mapping: dict, release, sizes: dict) -> str:
    t = TEXT[lang]
    root = "../" * dest.count("/")
    pictures = root + "images/"
    suffix = "" if lang == "en" or t.get("partial") else "." + lang
    guide = link_to(lang, dest, "manual/index.html")
    video = VIDEOS.get(lang, VIDEOS["en"])  # the presentation, on YouTube
    features = link_to(lang, dest, "features.html")
    roadmap = link_to(lang, dest, "roadmap.html")
    guide_note = f"<small>{html.escape(t['guide_note'])}</small>\n" if t.get("partial") else ""
    chips = "".join(f"<li>{html.escape(name)}</li>" for name in UI_LANGUAGES)
    more = html.escape(t["languages_more"]).format(
        issue=f'<a href="{REPO_URL}/issues/new/choose">{html.escape(t["issue_link"])}</a>',
        translate=f'<a href="{REPO_URL}/tree/main/translations">{html.escape(t["translate_link"])}</a>')
    cards = "".join(
        f'<div class="card usage"><span class="icon" aria-hidden="true">{icon}</span><h3>{html.escape(a)}</h3><p>{html.escape(b)}</p>'
        f'<ul>{"".join(f"<li>{html.escape(x)}</li>" for x in items)}</ul></div>' for icon, a, b, items in t["cards"])
    badges = "".join(f"<li>{html.escape(x)}</li>" for x in t["badges"])
    safety = "".join(f'<div><h3>{html.escape(a)}</h3><p>{html.escape(b)}</p></div>' for a, b in t["safety"])
    showcase = showcase_rows(t, root, suffix, sizes)
    groups = "".join(
        f'<div class="group"><h3>{html.escape(title)}</h3><ul>'
        + "".join(f'<li><span aria-hidden="true">{icon}</span><b>{html.escape(a)}</b><small>{html.escape(b)}</small></li>'
                  for icon, a, b in items)
        + "</ul></div>" for title, items in t["groups"])
    if release:
        note = html.escape(t["version_line"].format(version=release["version"], date=release["date"]))
        notes = f' · <a href="{release["url"]}">{html.escape(t["release_notes"])}</a>'
    else:
        note, notes = "", ""
    data = html.escape(downloads_data(lang, release), quote=True)
    alt = html.escape(t["tagline"], quote=True)
    content = f"""<div class="home">
<section class="hero"><div>
<h1>Open Jingle Palette</h1>
<p class="tagline">{html.escape(t['tagline'])}</p>
<p>{html.escape(t['lede'])}</p>
<ul class="badges">{badges}</ul>
<div class="actions"><a id="cta" class="button primary" href="download.html" data-template="{html.escape(t['cta_os'])}" data-downloads="{data}">{html.escape(t['cta'])}</a>
<a class="button" href="{video}">{html.escape(t['video_button'])}</a>
<a class="button" href="{guide}">{html.escape(t['cta_guide'])}</a></div>
{guide_note}
<small><span id="cta-note">{note}</span></small>
<small><a href="download.html">{html.escape(t['other_systems'])}</a>{notes}</small>
</div>
<figure class="demo"><video autoplay muted loop playsinline controls preload="metadata" poster="{pictures}demo{suffix}.webp" width="1440" height="810" aria-label="{alt}">
<source src="{pictures}demo{suffix}.mp4" type="video/mp4"><img src="{pictures}demo{suffix}.webp" alt="{alt}"></video>
<figcaption>{html.escape(t['demo_caption'])}<br>
<a href="{video}">{html.escape(t['demo_more'])}</a></figcaption></figure>
</section>
<h2>{html.escape(t['who'])}</h2>
<div class="cards usages">{cards}</div>
<section class="safety"><h2>{html.escape(t['safety_title'])}</h2><div>{safety}</div></section>
<h2>{html.escape(t['highlights'])}</h2>
{showcase}
<div class="groups">{groups}</div>
<p><a class="button" href="{features}">{html.escape(t['all_features'])}</a></p>
<p><a href="{guide}">{html.escape(t['manual'])}</a> · <a href="{features}">{html.escape(t['features'])}</a> · <a href="{roadmap}">{html.escape(t['roadmap'])}</a></p>
<p>{html.escape(t['ask_feature'])} <a class="button" href="{REPO_URL}/issues/new?template=feature_request.yml">{html.escape(t['ask_button'])}</a></p>
<h2>{html.escape(t['screens'])}</h2>
<div class="cards" style="grid-template-columns:repeat(auto-fit,minmax(20rem,1fr))">
<div class="shot"><img src="{pictures}screenshot-dark{suffix}.webp" alt="" width="2560" height="1600" loading="lazy"></div>
<div class="shot"><img src="{pictures}screenshot-light{suffix}.webp" alt="" width="2560" height="1600" loading="lazy"></div>
</div>
<section class="yours"><h2>{html.escape(t['yours_title'])}</h2><p>{html.escape(t['yours_text'])}</p>
<p><a class="button primary" href="{REPO_URL}/discussions">{html.escape(t['yours_button'])}</a></p></section>
<h2>{html.escape(t['languages'])}</h2>
<p>{html.escape(t['languages_text'])}</p>
<ul class="chips">{chips}</ul>
<p>{more}</p>
<h2>{html.escape(t['free'])}</h2>
<p>{html.escape(t['free_text'])}</p>
<p><a class="button" href="{REPO_URL}">{html.escape(t['source'])}</a></p>
</div>"""
    ld = {"@context": "https://schema.org", "@type": "SoftwareApplication", "name": "Open Jingle Palette",
          "applicationCategory": "MultimediaApplication", "operatingSystem": "Linux, Windows, macOS",
          "description": t["description"], "url": page_url(dest), "inLanguage": t["lang"],
          "license": "https://www.gnu.org/licenses/gpl-3.0.html",
          "offers": {"@type": "Offer", "price": "0", "priceCurrency": "EUR"}}
    if release:
        ld["softwareVersion"] = release["version"]
    extra = f'<script type="application/ld+json">{json.dumps(ld)}</script>\n'
    return layout(lang, dest, "Open Jingle Palette – " + t["tagline"], t["description"], content, mapping,
                  home=True, extra_head=extra)


def render_partial_download(lang: str, dest: str, mapping: dict, release) -> str:
    t = TEXT[lang]
    root = "../" * dest.count("/")
    content = (f'<main><div class="doc"><article><h1>{html.escape(t["download"])}</h1>'
               f'{download_box(lang, release)}'
               f'<p>{html.escape(t["download_note"])} <a href="{root}download.html">{html.escape(t["download_note_link"])}</a></p>'
               f'</article></div></main>')
    return layout(lang, dest, t["download"] + " – Open Jingle Palette", t["description"], content, mapping)


def render_page(source: str, lang: str, dest: str, mapping: dict, assets: dict, sizes: dict, release, index: list) -> str:
    text = (ROOT / source).read_text(encoding="utf-8")
    converter = markdown.Markdown(extensions=["tables", "fenced_code", "sane_lists", "toc"],
                                  # Anchors keep the accents, as on GitHub: the links between
                                  # pages are written for both.
                                  extension_configs={"toc": {"permalink": False, "slugify": slugify_unicode}})
    body = converter.convert(text)
    body = rewrite_links(body, source, dest, mapping, assets)
    body = size_images(body, dest, sizes)
    body = drop_language_links(body)
    heading = re.search(r"<h1[^>]*>(.*?)</h1>", body, re.S)
    page_title = plain(heading.group(1)) if heading else "Open Jingle Palette"
    title = page_title if page_title == "Open Jingle Palette" else page_title + " – Open Jingle Palette"
    if destination_is(dest, "roadmap.html"):
        newest = tuple(int(n) for n in release["version"].split(".")[:2]) if release else None
        t = TEXT[lang]
        body = roadmap.transform(body, t, newest)
        body += (f'<p>{html.escape(t["ask_feature"])} <a class="button" '
                 f'href="{REPO_URL}/issues/new?template=feature_request.yml">{html.escape(t["ask_button"])}</a></p>')
    if destination_is(dest, "download.html"):
        body = re.sub(r"(</h1>.*?</p>)", lambda m: m.group(1) + download_box(lang, release), body, count=1, flags=re.S)
    index.extend(search_entries(body, dest, page_title))
    toc = toc_html(converter.toc_tokens) if converter.toc_tokens else ""
    t = TEXT[lang]
    if toc:
        aside = f'<aside class="toc"><details open><summary>{html.escape(t["on_this_page"])}</summary>{toc}</details></aside>'
        content = f'<main><div class="doc with-toc"><article>{body}</article>{aside}</div></main>'
    else:
        content = f'<main><div class="doc"><article>{body}</article></div></main>'
    return layout(lang, dest, title, describe(body, t["description"]), content, mapping)


def destination_is(dest: str, name: str) -> bool:
    return counterpart(dest) == name


# ---------------------------------------------------------------------------
# Whole site

def sitemap(mapping: dict) -> str:
    entries = ""
    for _, (lang, dest) in sorted(mapping.items(), key=lambda item: item[1][1]):
        alternates = "".join(
            f'<xhtml:link rel="alternate" hreflang="{TEXT[other]["lang"]}" href="{page_url(target)}"/>'
            for other, target in twins(dest, mapping).items())
        entries += f"<url><loc>{page_url(dest)}</loc>{alternates}</url>\n"
    return ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">\n'
            + entries + "</urlset>\n")


def not_found() -> str:
    t = TEXT["en"]
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{t['not_found']} – Open Jingle Palette</title><link rel="stylesheet" href="{SITE_URL}style.css"></head>
<body><main><h1>{t['not_found']}</h1><p>{t['not_found_text']}</p>
<p><a class="button primary" href="{SITE_URL}">Open Jingle Palette</a></p></main></body></html>
"""


def main() -> int:
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "site")
    if not out.is_absolute():
        out = ROOT / out
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)

    mapping = pages()
    assets, sizes = prepare_assets(out)
    release = releases.latest()
    if release is None:
        print("note: the latest release could not be read; the download page will link to GitHub", file=sys.stderr)

    indexes = {code: [] for code in LANGS if not TEXT[code].get("partial")}
    for source, (lang, dest) in mapping.items():
        target = out / dest
        target.parent.mkdir(parents=True, exist_ok=True)
        if source.startswith("virtual:download"):
            target.write_text(render_partial_download(lang, dest, mapping, release), encoding="utf-8")
        elif source.startswith("virtual:") or (source.startswith("README") and not source.startswith("docs/")):
            target.write_text(render_home(lang, dest, mapping, release, sizes), encoding="utf-8")
        else:
            target.write_text(render_page(source, lang, dest, mapping, assets, sizes, release, indexes[lang]),
                              encoding="utf-8")
    for lang, entries in indexes.items():
        (out / f"search-{lang}.json").write_text(json.dumps(entries, ensure_ascii=False, separators=(",", ":")),
                                                 encoding="utf-8")

    # Files copied as they are to the root of the site (search engine verification…).
    static = TOOL / "static"
    for path in sorted(static.glob("*")) if static.is_dir() else []:
        shutil.copyfile(path, out / path.name)
    for name in ("style.css", "site.js"):
        shutil.copyfile(TOOL / "assets" / name, out / name)
    shutil.copyfile(ROOT / "resources" / "openjp.svg", out / "favicon.svg")
    (out / "sitemap.xml").write_text(sitemap(mapping), encoding="utf-8")
    (out / "robots.txt").write_text(f"User-agent: *\nAllow: /\nSitemap: {SITE_URL}sitemap.xml\n", encoding="utf-8")
    (out / "404.html").write_text(not_found(), encoding="utf-8")
    (out / ".nojekyll").write_text("", encoding="utf-8")

    print(f"{len(mapping)} pages and {len(assets)} pictures written to {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
