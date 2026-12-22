# SPDX-License-Identifier: GPL-3.0-or-later
"""Turns the roadmap page (a Markdown list of versions with checkboxes) into one card per version.

The Markdown files stay as they are, readable on GitHub; only the web page changes. A version is
"released" when it is not newer than the latest release, "in progress" when some of its items are
ticked, "planned" otherwise.
"""
import html
import re

VERSION = re.compile(r"^(\d+)\.(\d+) — ")
DONE = re.compile(r"<li>\s*\[x\]\s*", re.I)
TODO = re.compile(r"<li>\s*\[ \]\s*")
TICK = '<span class="tick" role="img" aria-label="{label}"></span>'


def plain(fragment: str) -> str:
    return html.unescape(re.sub(r"<[^>]+>", "", fragment)).strip()


def mark_items(section: str, t: dict) -> str:
    """Replaces the [x] and [ ] of the list items by round icons."""
    section = DONE.sub('<li class="done">' + TICK.format(label=html.escape(t["rm_done"])), section)
    return TODO.sub('<li class="todo">' + TICK.format(label=html.escape(t["rm_todo"])), section)


def transform(body: str, t: dict, latest) -> str:
    """`latest` is the (major, minor) of the latest release, or None when it is not known."""
    parts = re.split(r'(?=<h2 id=")', body)
    intro, sections = parts[0], parts[1:]
    cards, pills = [], []
    for section in sections:
        section = re.sub(r"\s*<hr\s*/?>\s*$", "\n", section)
        head = re.match(r'<h2 id="([^"]*)">(.*?)</h2>', section, re.S)
        version = VERSION.match(plain(head.group(2))) if head else None
        if not version:
            cards.append(mark_items(section, t))
            continue
        ident, title = head.group(1), head.group(2)
        done, todo = len(DONE.findall(section)), len(TODO.findall(section))
        key = (int(version.group(1)), int(version.group(2)))
        if latest is not None and key <= latest or latest is None and todo == 0:
            status = "released"
        elif done > 0:
            status = "progress"
        else:
            status = "planned"
        pills.append(f'<a class="pill {status}" href="#{ident}">{version.group(1)}.{version.group(2)}</a>')
        rest = mark_items(section[head.end():], t)
        badge = f'<span class="badge {status}">{html.escape(t["rm_" + status])}</span>'
        count = ""
        if status != "released" and done + todo:
            count = (f'<span class="count">{done} / {done + todo}</span>'
                     f'<span class="bar" aria-hidden="true"><span style="width:{round(100 * done / (done + todo))}%">'
                     f"</span></span>")
        header = f'<div class="version-head"><h2 id="{ident}">{title}</h2>{badge}{count}</div>'
        if status == "released":
            # The description stays in view; the list of what was done is folded.
            lead = re.match(r"((?:\s*<p>.*?</p>)*)(.*)", rest, re.S)
            items = done + todo or len(re.findall(r"<li", rest))
            detail = (f'<details><summary>{html.escape(t["rm_details"])} ({items})</summary>{lead.group(2)}</details>'
                      if lead.group(2).strip() else "")
            rest = lead.group(1) + detail
        cards.append(f'<section class="version {status}">{header}{rest}</section>\n')
    legend = "".join(f'<span class="badge {key}">{html.escape(t["rm_" + key])}</span>'
                     for key in ("released", "progress", "planned"))
    intro = re.sub(r"<p>[^<]*✅[^<]*🚧[^<]*</p>", f'<p class="legend">{legend}</p>', intro, count=1, flags=re.S)
    timeline = f'<nav class="timeline" aria-label="{html.escape(t["roadmap"])}">{"".join(pills)}</nav>'
    return intro + timeline + "".join(cards)
