# SPDX-License-Identifier: GPL-3.0-or-later
"""The files of the latest release, read from the public GitHub API when the site is built.

Nothing is needed to read it (no key). If the API cannot be reached the site is still built,
with a link to the releases page instead of the list of files.
"""
import json
import os
import re
import urllib.request

API = "https://api.github.com/repos/flomine/open-jingle-palette/releases/latest"

# File name pattern -> (system, kind). The order matters: the first match wins.
KINDS = (
    (r"-setup\.exe$", "windows", "windows-installer"),
    (r"windows-x64\.zip$", "windows", "windows-portable"),
    (r"\.AppImage$", "linux", "linux-appimage"),
    (r"\.flatpak$", "linux", "linux-flatpak"),
    (r"\.dmg$", "macos", "macos-dmg"),
)


def latest(timeout: float = 15.0):
    """{"version", "date", "url", "files": [{"name", "url", "megabytes", "system", "kind", "beta"}]}
    for the latest release, or None."""
    request = urllib.request.Request(API, headers={"Accept": "application/vnd.github+json",
                                                   "User-Agent": "open-jingle-palette-site"})
    token = os.environ.get("GITHUB_TOKEN")
    if token:
        request.add_header("Authorization", f"Bearer {token}")
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            data = json.load(response)
    except (OSError, ValueError):
        return None
    files = []
    for asset in data.get("assets", []):
        for pattern, system, kind in KINDS:
            if re.search(pattern, asset["name"]):
                files.append({"name": asset["name"], "url": asset["browser_download_url"],
                              "megabytes": round(asset["size"] / 1_000_000), "system": system, "kind": kind,
                              "beta": "beta" in asset["name"]})
                break
    if not files:
        return None
    return {"version": data["tag_name"].lstrip("v"), "date": data["published_at"][:10],
            "url": data["html_url"], "files": files}
