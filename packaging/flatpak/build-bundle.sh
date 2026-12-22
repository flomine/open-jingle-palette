#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds a single-file Flatpak (.flatpak) of Open Jingle Palette from the working tree, to
# attach to a release. Unlike build-flatpak.sh it needs only flatpak and flatpak-builder
# and installs nothing; it is what the CI uses.
#
# Usage: packaging/flatpak/build-bundle.sh <version> <output-directory> [build-directory]
#
# The runtime (org.kde.Platform and Sdk 6.11) is installed from Flathub if missing. The
# bundle remembers where to find the runtime, so installing it on another computer
# fetches the runtime by itself.

set -eu

VERSION=$1
SOURCE_DIR=$(cd "$(dirname "$0")/../.." && pwd)
OUT_DIR=$(mkdir -p "$2" && cd "$2" && pwd)
BUILD_DIR=$(realpath -m "${3:-$SOURCE_DIR/build-flatpak-bundle}")
APP_ID=io.github.flomine.open-jingle-palette
MANIFEST="$SOURCE_DIR/packaging/flatpak/$APP_ID.yml"
ARCH=$(uname -m)

mkdir -p "$BUILD_DIR"
# The same manifest, with the sources taken from this working tree instead of a tag.
LOCAL="$BUILD_DIR/$APP_ID.yml"
python3 - "$MANIFEST" "$SOURCE_DIR" "$LOCAL" <<'PY'
import re, sys
manifest, source, out = sys.argv[1:4]
text = open(manifest, encoding="utf-8").read()
text, count = re.subn(r"      - type: git\n        url: [^\n]*\n        tag: [^\n]*\n        commit: [^\n]*\n",
                      "      - type: dir\n        path: %s\n        skip:\n          - build\n"
                      "          - build-flatpak\n          - build-flatpak-bundle\n"
                      "          - build-screenshots\n          - build-appimage\n          - .git\n" % source, text)
if count != 1:
    sys.exit("the git source of the manifest was not found")
open(out, "w", encoding="utf-8").write(text)
PY

flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak-builder --user --force-clean --install-deps-from=flathub \
    --state-dir="$BUILD_DIR/state" --repo="$BUILD_DIR/repo" "$BUILD_DIR/app" "$LOCAL"

BUNDLE="$OUT_DIR/OpenJinglePalette-$VERSION-$ARCH.flatpak"
flatpak build-bundle --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo \
    "$BUILD_DIR/repo" "$BUNDLE" "$APP_ID"
echo "Built $BUNDLE"
