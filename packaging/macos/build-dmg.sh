#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Packages the macOS build of Open Jingle Palette as a disk image (.dmg).
#
# Usage: packaging/macos/build-dmg.sh <build-directory> <version> <output-directory>
#
# The build directory must contain openjp.app (see docs/BUILDING.md). The libraries (Qt,
# FFmpeg, SoundTouch, RtMidi) are copied into the app with macdeployqt. The result is signed
# ad hoc, not with an Apple developer identity, so macOS asks for a confirmation the first
# time it is opened (see docs/DOWNLOAD.md). macOS support is still in beta.

set -eu

BUILD_DIR=$(cd "$1" && pwd)
VERSION=$2
OUT_DIR=$(mkdir -p "$3" && cd "$3" && pwd)
ARCH=$(uname -m)
case "$ARCH" in arm64) ARCH=arm64 ;; x86_64) ARCH=x64 ;; esac

STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT

cp -R "$BUILD_DIR/openjp.app" "$STAGE/Open Jingle Palette.app"
macdeployqt "$STAGE/Open Jingle Palette.app"
# Apple silicon refuses to run code that is not signed at all: sign it ad hoc.
codesign --force --deep --sign - "$STAGE/Open Jingle Palette.app"
cp "$BUILD_DIR/../LICENSE" "$STAGE/" 2>/dev/null || true
ln -s /Applications "$STAGE/Applications"

DMG="$OUT_DIR/OpenJinglePalette-$VERSION-macos-$ARCH-beta.dmg"
rm -f "$DMG"
hdiutil create -volname "Open Jingle Palette" -srcfolder "$STAGE" -ov -format UDZO "$DMG"
echo "Built $DMG"
