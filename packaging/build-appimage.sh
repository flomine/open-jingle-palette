#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds a portable Linux AppImage of Open Jingle Palette.
#
# Usage: packaging/build-appimage.sh [build-directory]
#
# Needs the normal build dependencies plus curl. The AppImage runs on
# distributions at least as recent as the one it was built on.

set -eu

SOURCE_DIR=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR=$(realpath -m "${1:-$SOURCE_DIR/build-appimage}")
TOOLS_DIR="$BUILD_DIR/tools"
APP_DIR="$BUILD_DIR/AppDir"
APP_ID=io.github.flomine.open-jingle-palette

VERSION=$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' "$SOURCE_DIR/CMakeLists.txt" | head -n 1)
if git -C "$SOURCE_DIR" describe --tags --exact-match >/dev/null 2>&1; then
    VERSION=$(git -C "$SOURCE_DIR" describe --tags --exact-match | sed 's/^v//')
fi
ARCH=$(uname -m)

cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DOJP_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR"
rm -rf "$APP_DIR"
DESTDIR="$APP_DIR" cmake --install "$BUILD_DIR"

mkdir -p "$TOOLS_DIR"
for tool in linuxdeploy linuxdeploy-plugin-qt; do
    file="$TOOLS_DIR/$tool-$ARCH.AppImage"
    if [ ! -x "$file" ]; then
        curl -fsSL -o "$file" \
            "https://github.com/linuxdeploy/$tool/releases/download/continuous/$tool-$ARCH.AppImage"
        chmod +x "$file"
    fi
done

# The Qt plugin finds Qt through qmake.
if [ -z "${QMAKE:-}" ]; then
    QMAKE=$(command -v qmake6 || command -v qmake || true)
fi
export QMAKE
# SVG support for the icons.
export EXTRA_QT_MODULES="svg"
# Run the tools without FUSE (containers, CI).
export APPIMAGE_EXTRACT_AND_RUN=1
export LDAI_OUTPUT="$BUILD_DIR/OpenJinglePalette-$VERSION-$ARCH.AppImage"
export PATH="$TOOLS_DIR:$PATH"

cd "$BUILD_DIR"
"$TOOLS_DIR/linuxdeploy-$ARCH.AppImage" \
    --appdir "$APP_DIR" \
    --plugin qt \
    --desktop-file "$APP_DIR/usr/share/applications/$APP_ID.desktop" \
    --icon-file "$APP_DIR/usr/share/icons/hicolor/scalable/apps/$APP_ID.svg" \
    --output appimage

echo "Created $LDAI_OUTPUT"
