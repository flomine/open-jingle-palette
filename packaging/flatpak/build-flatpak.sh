#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the Flatpak of Open Jingle Palette from the working tree, installs it for
# the current user and checks the manifest and the appstream file with the linter
# of Flathub.
#
# Usage: packaging/flatpak/build-flatpak.sh [build-directory]
#
# Needs flatpak, org.flatpak.Builder, and the KDE platform and SDK of the manifest:
#   flatpak install --user flathub org.flatpak.Builder org.kde.Platform//6.11 org.kde.Sdk//6.11

set -eu

SOURCE_DIR=$(cd "$(dirname "$0")/../.." && pwd)
BUILD_DIR=$(realpath -m "${1:-$SOURCE_DIR/build-flatpak}")
APP_ID=io.github.flomine.open-jingle-palette
MANIFEST="$SOURCE_DIR/packaging/flatpak/$APP_ID.yml"

mkdir -p "$BUILD_DIR"
# The same manifest, with the sources taken from this working tree instead of a tag.
LOCAL="$BUILD_DIR/$APP_ID.yml"
python3 - "$MANIFEST" "$SOURCE_DIR" "$LOCAL" <<'PY'
import re, sys
manifest, source, out = sys.argv[1:4]
text = open(manifest, encoding="utf-8").read()
text = re.sub(r"      - type: git\n        url: [^\n]*\n        tag: [^\n]*\n        commit: [^\n]*\n",
              "      - type: dir\n        path: %s\n        skip:\n          - build\n          - build-flatpak\n"
              "          - build-screenshots\n          - .git\n" % source, text)
open(out, "w", encoding="utf-8").write(text)
PY

flatpak run org.flatpak.Builder --user --force-clean --install \
    --state-dir="$BUILD_DIR/state" --repo="$BUILD_DIR/repo" \
    "$BUILD_DIR/app" "$LOCAL"

echo "Manifest and appstream checks:"
flatpak run --command=flatpak-builder-lint org.flatpak.Builder manifest "$MANIFEST" || true
flatpak run --command=flatpak-builder-lint org.flatpak.Builder appstream \
    "$SOURCE_DIR/packaging/$APP_ID.metainfo.xml" || true
flatpak run --command=flatpak-builder-lint org.flatpak.Builder repo "$BUILD_DIR/repo" || true
echo "Run it with: flatpak run $APP_ID"
