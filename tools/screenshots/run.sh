#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Regenerates the screenshots of the user manual in docs/manual/images, and the
# demonstration video of the website in docs/images.
#
# Usage: tools/screenshots/run.sh [build-directory]
#
# Needs xvfb-run (package xvfb), ffmpeg and a build configured with
# -DOJP_BUILD_SCREENSHOTS=ON.

set -eu

SOURCE_DIR=$(cd "$(dirname "$0")/../.." && pwd)
BUILD_DIR=${1:-$SOURCE_DIR/build-screenshots}

cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" -G Ninja -DOJP_BUILD_SCREENSHOTS=ON -DOJP_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR" --target openjp_screenshots

# The same look and the same order of the buttons on every computer, whatever its desktop.
export QT_QPA_PLATFORMTHEME=generic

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

    # The video of the home page and its still picture.
    suffix=.$folder
    [ "$lang" = en ] && suffix=
    video="$SOURCE_DIR/docs/images/demo$suffix.mp4"
    tmp=$(mktemp -d)
    OJP_SCREENSHOT_CLEAN=1 OJP_VIDEO="$video" QT_QPA_PLATFORM=xcb \
        xvfb-run -a -s "-screen 0 1920x1080x24" "$BUILD_DIR/openjp_screenshots" "$lang" "$tmp"
    ffmpeg -y -loglevel error -ss 6 -i "$video" -frames:v 1 "$SOURCE_DIR/docs/images/demo$suffix.png"
    # Two pictures of the home page, cut out of the video.
    ffmpeg -y -loglevel error -ss 15 -i "$video" -frames:v 1 -vf crop=534:612:453:98 \
        "$SOURCE_DIR/docs/images/feature-effects$suffix.png"
    ffmpeg -y -loglevel error -ss 30.5 -i "$video" -frames:v 1 -vf crop=858:405:291:201 \
        "$SOURCE_DIR/docs/images/feature-waveform$suffix.png"
    rm -rf "$tmp"
done
