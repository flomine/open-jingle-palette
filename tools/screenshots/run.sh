#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Regenerates the screenshots of the user manual in docs/manual/images.
#
# Usage: tools/screenshots/run.sh [build-directory]
#
# Needs xvfb-run (package xvfb) and a build configured with
# -DOJP_BUILD_SCREENSHOTS=ON.

set -eu

SOURCE_DIR=$(cd "$(dirname "$0")/../.." && pwd)
BUILD_DIR=${1:-$SOURCE_DIR/build-screenshots}

cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" -G Ninja -DOJP_BUILD_SCREENSHOTS=ON -DOJP_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR" --target openjp_screenshots

for lang in en fr es pt_BR; do
    folder=${lang%%_*}
    out="$SOURCE_DIR/docs/manual/images/$folder"
    rm -rf "$out"
    QT_QPA_PLATFORM=xcb xvfb-run -a -s "-screen 0 1920x1080x24" \
        "$BUILD_DIR/openjp_screenshots" "$lang" "$out"

    # The light colour scheme: only the overview is kept.
    tmp=$(mktemp -d)
    OJP_SCREENSHOT_SCHEME=light QT_QPA_PLATFORM=xcb xvfb-run -a -s "-screen 0 1920x1080x24" \
        "$BUILD_DIR/openjp_screenshots" "$lang" "$tmp"
    cp "$tmp/overview.png" "$out/overview-light.png"
    cp "$tmp/settings.png" "$out/settings-light.png"
    rm -rf "$tmp"
done
