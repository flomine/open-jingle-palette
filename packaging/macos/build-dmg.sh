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

# macdeployqt can leave references to Homebrew behind. The program would then load a second
# copy of Qt on a Mac that has it: point them at the copies inside the app.
APP="$STAGE/Open Jingle Palette.app"
# It also forgets frameworks that only a plugin needs, such as QtSvg for the icons.
find "$APP/Contents/PlugIns" -type f -name '*.dylib' | while IFS= read -r plugin; do
    otool -L "$plugin" | awk '/^[ \t]/ { print $1 }' | grep '^@rpath/.*\.framework/' |
        while IFS= read -r library; do
        framework=${library#@rpath/}
        framework=${framework%%/*}
        if [ ! -d "$APP/Contents/Frameworks/$framework" ]; then
            source=$(cd "$(brew --prefix)/lib/$framework" && pwd -P)
            cp -R "$source" "$APP/Contents/Frameworks/$framework"
            chmod -R u+w "$APP/Contents/Frameworks/$framework"
        fi
    done
done
find "$APP/Contents" -type f | while IFS= read -r file; do
    file -b "$file" | grep -q 'Mach-O' || continue
    otool -l "$file" | awk '/cmd LC_RPATH/ { getline; getline; print $2 }' |
        grep -E '^(/opt/homebrew|/usr/local)' | sort -u | while IFS= read -r rpath; do
        install_name_tool -delete_rpath "$rpath" "$file"
    done
    # The indented lines of "otool -L" are the libraries that the file needs.
    otool -L "$file" | awk '/^[ \t]/ { print $1 }' | grep -E '^(/opt/homebrew|/usr/local)' |
        while IFS= read -r library; do
        case "$library" in
            *.framework/*) inside=$(echo "$library" | sed 's|.*/\([^/]*\.framework/\)|\1|') ;;
            *) inside=$(basename "$library") ;;
        esac
        if [ ! -e "$APP/Contents/Frameworks/$inside" ]; then
            echo "$file needs $library, which is not in the app" >&2
            exit 1
        fi
        install_name_tool -change "$library" "@executable_path/../Frameworks/$inside" "$file"
    done
done
if ! otool -l "$APP/Contents/MacOS/openjp" | grep -q '@executable_path/../Frameworks'; then
    install_name_tool -add_rpath "@executable_path/../Frameworks" "$APP/Contents/MacOS/openjp"
fi

# Apple silicon refuses to run code that is not signed at all: sign it ad hoc.
codesign --force --deep --sign - "$STAGE/Open Jingle Palette.app"
cp "$BUILD_DIR/../LICENSE" "$STAGE/" 2>/dev/null || true
ln -s /Applications "$STAGE/Applications"

DMG="$OUT_DIR/OpenJinglePalette-$VERSION-macos-$ARCH-beta.dmg"
rm -f "$DMG"
hdiutil create -volname "Open Jingle Palette" -srcfolder "$STAGE" -ov -format UDZO "$DMG"
echo "Built $DMG"
