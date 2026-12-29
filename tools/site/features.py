# SPDX-License-Identifier: GPL-3.0-or-later
"""Turns the feature list (a Markdown page of sections and bullets) into one card per section.

The Markdown files stay as they are, readable on GitHub; only the web page changes.
"""
import html
import re

# One per section, in the order of the page, the same in every language.
ICONS = ("🔘", "▶️", "🎛️", "📦", "🧩", "🖥️", "🕛", "🔊", "🎹", "💾")


def by_use(t: dict) -> str:
    """The same features seen from what one does with the program."""
    cards = "".join(
        f'<section class="topic"><h3><span aria-hidden="true">{icon}</span> {html.escape(title)}</h3>'
        f'<ul>{"".join(f"<li>{html.escape(item)}</li>" for item in items)}</ul>'
        f'<p class="more"><a href="#all-features">{html.escape(t["uses_more"])}</a></p></section>'
        for icon, title, items in t["uses"])
    return f'<h2 class="part">{html.escape(t["by_use"])}</h2><div class="uses">{cards}</div>'


def transform(body: str, t: dict) -> str:
    parts = re.split(r'(?=<h2 id=")', body)
    intro, sections = parts[0], parts[1:]
    links, cards = [], []
    for number, section in enumerate(sections):
        head = re.match(r'<h2 id="([^"]*)">(.*?)</h2>', section, re.S)
        ident, title = head.group(1), head.group(2)
        icon = f'<span aria-hidden="true">{ICONS[number % len(ICONS)]}</span> '
        links.append(f'<a href="#{ident}">{icon}{title}</a>')
        rest = re.sub(r"\s*<hr\s*/?>\s*$", "", section[head.end():])
        cards.append(f'<section class="topic"><h2 id="{ident}">{icon}{title}</h2>{rest}</section>')
    return (f'<div class="featlist">{intro}{by_use(t)}<h2 class="part" id="all-features">{html.escape(t["all_features_title"])}</h2>'
            f'<nav class="jumps">{"".join(links)}</nav><div class="topics">{"".join(cards)}</div></div>')
