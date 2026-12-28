#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks what the compiler does not: what usually goes wrong on the day of a release.

Version numbers that disagree, a translation left unfinished, a page of the
documentation missing in one language, a dead link, a broken website.

    python3 tools/check_release.py            # on any commit
    python3 tools/check_release.py --tag v1.8.0   # before publishing that version
"""

import argparse
import html.parser
import re
import subprocess
import sys
import tempfile
import urllib.parse
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LANGUAGES = ("fr", "es", "pt")
problems = []


def problem(message):
    problems.append(message)


def read(path):
    return path.read_text(encoding="utf-8")


def rel(path):
    return path.relative_to(ROOT).as_posix()


def check_versions(tag):
    found = re.search(r"^\s*VERSION ([0-9.]+)$", read(ROOT / "CMakeLists.txt"), re.M)
    if not found:
        return problem("CMakeLists.txt: no version")
    version = found.group(1)
    metainfo = ET.parse(ROOT / "packaging/io.github.flomine.open-jingle-palette.metainfo.xml")
    releases = [r.get("version") for r in metainfo.iter("release")]
    if not releases or releases[0] != version:
        problem(f"metainfo: the newest release is {releases[:1]}, CMakeLists.txt says {version}")
    if tag:
        if tag != f"v{version}" and not tag.startswith(f"v{version}-"):
            problem(f"the tag {tag} does not match the version {version} of CMakeLists.txt")
        notes = ROOT / "docs/release-notes" / f"{tag}.md"
        if not notes.is_file() or not read(notes).strip():
            problem(f"no release notes: {rel(notes)}")


def check_translations():
    sources = {}
    for file in sorted((ROOT / "translations").glob("*.ts")):
        messages = set()
        for context in ET.parse(file).iter("context"):
            name = context.findtext("name")
            for message in context.iter("message"):
                source = message.findtext("source") or ""
                translation = message.find("translation")
                messages.add((name, source, message.findtext("comment") or ""))
                if translation is None or translation.get("type"):
                    problem(f"{rel(file)}: unfinished or obsolete: {source!r}")
                    continue
                forms = [f.text or "" for f in translation.findall("numerusform")] or [translation.text or ""]
                wanted = set(re.findall(r"%\d", source))
                for form in forms:
                    if not form.strip():
                        problem(f"{rel(file)}: empty translation: {source!r}")
                    elif set(re.findall(r"%\d", form)) != wanted:
                        problem(f"{rel(file)}: not the same %1, %2 as the source: {source!r} -> {form!r}")
        sources[rel(file)] = messages
    if sources:
        every = set().union(*sources.values())
        for file, messages in sources.items():
            if every - messages:
                problem(f"{file}: {len(every - messages)} message(s) missing, run the openjp_lupdate target")


def english_pages():
    pages = [ROOT / "README.md", *sorted((ROOT / "docs").glob("*.md")), *sorted((ROOT / "docs/manual").glob("*.md"))]
    return [p for p in pages if not re.search(r"\.(%s)\.md$" % "|".join(LANGUAGES), p.name)]


def outline(path):
    """The levels of the headings and the ticks of the lists, which must not differ between languages."""
    text = re.sub(r"^```.*?^```", "```", read(path), flags=re.M | re.S)
    return ([len(h) for h in re.findall(r"^(#+) ", text, re.M)], re.findall(r"^\s*- \[([ x])\]", text, re.M))


def check_documentation():
    for page in english_pages():
        for language in LANGUAGES:
            other = page.with_name(f"{page.stem}.{language}.md")
            if not other.is_file():
                problem(f"missing translation: {rel(other)}")
                continue
            headings, ticks = outline(page)
            other_headings, other_ticks = outline(other)
            if headings != other_headings:
                problem(f"{rel(other)}: not the same headings as {rel(page)}")
            if ticks != other_ticks:
                problem(f"{rel(other)}: not the same ticked boxes as {rel(page)}")


def slugs(path):
    """The anchors GitHub gives to the headings of a page."""
    found = set()
    for title in re.findall(r"^#+ (.*)$", re.sub(r"^```.*?^```", "", read(path), flags=re.M | re.S), re.M):
        title = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", title)
        slug = re.sub(r"[^\w\- ]", "", title.strip().lower()).replace(" ", "-")
        number = 0
        while (slug if not number else f"{slug}-{number}") in found:
            number += 1
        found.add(slug if not number else f"{slug}-{number}")
    return found


def check_links():
    for page in sorted([*ROOT.glob("*.md"), *(ROOT / "docs").rglob("*.md")]):
        text = re.sub(r"^```.*?^```", "", read(page), flags=re.M | re.S)
        for target in re.findall(r"\]\(([^)\s]+)\)", text) + re.findall(r'(?:src|href|srcset)="([^"]+)"', text):
            if re.match(r"[a-z]+:", target):
                continue
            name, _, anchor = target.partition("#")
            destination = (page.parent / urllib.parse.unquote(name)).resolve() if name else page
            if not destination.exists():
                problem(f"{rel(page)}: dead link to {target}")
            elif anchor and destination.suffix == ".md" and urllib.parse.unquote(anchor) not in slugs(destination):
                problem(f"{rel(page)}: no such heading: {target}")


class Page(html.parser.HTMLParser):
    def __init__(self, text):
        super().__init__()
        self.ids, self.links = set(), []
        self.feed(text)

    def handle_starttag(self, tag, attributes):
        for name, value in attributes:
            if name == "id":
                self.ids.add(value)
            elif name in ("href", "src") and value:
                self.links.append(value)


def check_website():
    try:
        import markdown  # noqa: F401
    except ImportError:
        print("The Python module 'markdown' is missing: the website was not built.")
        return
    with tempfile.TemporaryDirectory() as folder:
        out = Path(folder)
        build = subprocess.run([sys.executable, "-B", str(ROOT / "tools/site/build.py"), folder],
                               capture_output=True, text=True)
        if build.returncode:
            return problem(f"the website cannot be built:\n{build.stderr}")
        pages = {p.resolve(): Page(read(p)) for p in out.rglob("*.html")}
        for path, page in pages.items():
            for link in page.links:
                if re.match(r"[a-z]+:|/", link):
                    continue
                name, _, anchor = link.partition("#")
                name = urllib.parse.unquote(name.partition("?")[0])
                destination = (path.parent / name).resolve() if name else path
                if destination.is_dir():
                    destination = destination / "index.html"
                where = path.relative_to(out.resolve()).as_posix()
                if not destination.exists():
                    problem(f"website, {where}: dead link to {link}")
                elif anchor and destination in pages and urllib.parse.unquote(anchor) not in pages[destination].ids:
                    problem(f"website, {where}: no such anchor: {link}")


def check_sources():
    files = subprocess.run(["git", "-C", str(ROOT), "ls-files"], capture_output=True, text=True)
    if files.returncode:
        return  # not a git checkout
    for name in files.stdout.splitlines():
        path = ROOT / name
        if name.startswith("third_party/") or not path.is_file():
            continue
        if path.suffix in (".cpp", ".h", ".py", ".sh") and "SPDX-License-Identifier" not in read(path)[:400]:
            problem(f"{name}: no licence line (SPDX-License-Identifier)")
        if path.suffix in (".cpp", ".h", ".py", ".sh", ".md", ".yml", ".txt", ".ts", ".xml"):
            if re.search(r"^(<{7} |>{7} )", read(path), re.M):
                problem(f"{name}: merge conflict markers")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--tag", help="the tag about to be published, for example v1.8.0")
    tag = parser.parse_args().tag
    check_versions(tag)
    check_translations()
    check_documentation()
    check_links()
    check_website()
    check_sources()
    for message in problems:
        print("FAIL ", message)
    print(f"{len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
