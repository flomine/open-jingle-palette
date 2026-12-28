#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Everything that can be checked by a machine before a release, in one command
# (see docs/RELEASING.md). Linux only.
#
# Usage: tools/release_tests.sh [vX.Y.Z]
#
# It builds from nothing into build-release/, refuses compiler warnings, runs the
# tests, then plays the program on virtual sound cards: the sound of the computer
# is not touched. With a tag, the version and the release notes are checked too.
# Without the PulseAudio server, its packages are downloaded into a cache folder
# (Debian and Ubuntu) and used from there: nothing is installed.

set -u

cd "$(dirname "$0")/.." || exit 1
BUILD=build-release
LOG=$BUILD/logs
rm -rf "$BUILD"
mkdir -p "$LOG"
FAILED=0

step() { # step <title> <log name> <command...>
    title=$1
    log=$LOG/$2.log
    shift 2
    printf '%-44s' "$title"
    if "$@" >"$log" 2>&1; then
        echo "ok"
    else
        echo "FAILED (see $log)"
        FAILED=$((FAILED + 1))
        return 1
    fi
}

build() {
    cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=Release && cmake --build "$BUILD" --parallel
}

no_warnings() {
    ! grep -i 'warning:' "$LOG/build.log"
}

# Makes a PulseAudio server available when the system has none.
find_pulseaudio() {
    command -v "${PULSEAUDIO:-pulseaudio}" >/dev/null && return 0
    cache=${XDG_CACHE_HOME:-$HOME/.cache}/openjp-release-tests
    root=$cache/root
    if [ ! -x "$root/usr/bin/pulseaudio" ]; then
        mkdir -p "$cache/debs" "$root"
        packages=$(apt-get install --simulate pulseaudio 2>/dev/null | awk '/^Inst /{print $2}')
        [ -n "$packages" ] || return 1
        (cd "$cache/debs" && apt-get download $packages) || return 1
        for package in "$cache"/debs/*.deb; do
            dpkg -x "$package" "$root" || return 1
        done
    fi
    libraries=$root/usr/lib/$(uname -m)-linux-gnu
    modules=$(dirname "$(find "$root/usr/lib" -name module-null-sink.so | head -n 1)")
    export PULSEAUDIO="$root/usr/bin/pulseaudio" PULSEAUDIO_MODULES="$modules"
    export LD_LIBRARY_PATH="$libraries:$libraries/pulseaudio:$modules"
    "$PULSEAUDIO" --version
}

on_virtual_cards() { # on_virtual_cards <test program>
    tools/testing/with-virtual-cards.sh "$BUILD/tests/$1" &&
        ! grep -q '^SKIP' "$LOG/$1.log"
}

step "Build from nothing" build build || exit 1
step "No compiler warning" warnings no_warnings
step "Tests" ctest ctest --test-dir "$BUILD" --output-on-failure
step "Versions, translations, documentation, site" checks \
    python3 -B tools/check_release.py ${1:+--tag "$1"}
if ! command -v "${PULSEAUDIO:-pulseaudio}" >/dev/null; then
    printf '%-44s' "Sound server for the virtual cards"
    if find_pulseaudio >"$LOG/pulseaudio.log" 2>&1; then
        echo "ok"
    else
        echo "FAILED (see $LOG/pulseaudio.log)"
        FAILED=$((FAILED + 1))
    fi
fi
step "Sound cards (virtual)" tst_devices on_virtual_cards tst_devices
step "User scenarios (virtual)" tst_scenarios on_virtual_cards tst_scenarios

if [ "$FAILED" -ne 0 ]; then
    echo "$FAILED step(s) failed: do not release."
    exit 1
fi
echo "All automatic checks passed. The manual ones are listed in docs/RELEASING.md."
