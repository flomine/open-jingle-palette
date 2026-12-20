#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Writes the manifest to submit to Flathub for a release: the same file with the
# tag and the commit of the release filled in.
#
# Usage: packaging/flatpak/prepare-flathub.sh <tag> <output-directory>
#   e.g. packaging/flatpak/prepare-flathub.sh v1.4.0 ~/flathub-submission

set -eu

TAG=${1:?usage: prepare-flathub.sh <tag> <output-directory>}
OUT=${2:?usage: prepare-flathub.sh <tag> <output-directory>}
SOURCE_DIR=$(cd "$(dirname "$0")/../.." && pwd)
APP_ID=io.github.flomine.open-jingle-palette

COMMIT=$(git -C "$SOURCE_DIR" rev-parse "$TAG^{commit}")
mkdir -p "$OUT"
sed -e "s/TAG_OF_THE_RELEASE/$TAG/" -e "s/COMMIT_OF_THE_RELEASE/$COMMIT/" \
    "$SOURCE_DIR/packaging/flatpak/$APP_ID.yml" > "$OUT/$APP_ID.yml"
echo "Written $OUT/$APP_ID.yml for $TAG ($COMMIT)"
