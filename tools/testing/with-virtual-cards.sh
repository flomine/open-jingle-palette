#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Runs a command against a private PulseAudio server that only has virtual sound
# cards. The sound of the computer is not touched: the server has its own folder
# and socket and loads no hardware driver.
#
# Usage: tools/testing/with-virtual-cards.sh <command> [arguments]
#
# Cards: ojp_hall (stereo), ojp_headphones (stereo), ojp_surround (8 channels).
# The command can remove and add cards with "pactl", as when one is unplugged.
#
# PULSEAUDIO and PULSEAUDIO_MODULES select another server binary and its modules.

set -eu

DIR=$(mktemp -d)
SERVER=${PULSEAUDIO:-pulseaudio}
MODULES=${PULSEAUDIO_MODULES:-}
PID=

cleanup() {
    [ -n "$PID" ] && kill "$PID" 2>/dev/null && wait "$PID" 2>/dev/null
    rm -rf "$DIR"
}
trap cleanup EXIT INT TERM

SOCKET="unix:$DIR/native"
HOME="$DIR" XDG_RUNTIME_DIR="$DIR" XDG_CONFIG_HOME="$DIR/config" PULSE_RUNTIME_PATH="$DIR/pulse" \
    "$SERVER" -n --daemonize=no --exit-idle-time=-1 --use-pid-file=no --disable-shm=yes \
    ${MODULES:+--dl-search-path="$MODULES"} \
    -L "module-native-protocol-unix socket=$DIR/native auth-anonymous=1" \
    -L "module-null-sink sink_name=ojp_hall norewinds=1 channels=2 sink_properties=device.description=ojp_hall" \
    -L "module-null-sink sink_name=ojp_headphones norewinds=1 channels=2 sink_properties=device.description=ojp_headphones" \
    -L "module-null-sink sink_name=ojp_surround norewinds=1 channels=8 channel_map=front-left,front-right,rear-left,rear-right,front-center,lfe,side-left,side-right sink_properties=device.description=ojp_surround" \
    >"$DIR/server.log" 2>&1 &
PID=$!

export PULSE_SERVER="$SOCKET"
export OJP_VIRTUAL_CARDS=1
unset OJP_NULL_AUDIO
for attempt in $(seq 50); do
    pactl info >/dev/null 2>&1 && break
    if ! kill -0 "$PID" 2>/dev/null || [ "$attempt" = 50 ]; then
        echo "The private sound server did not start:" >&2
        cat "$DIR/server.log" >&2
        exit 1
    fi
    sleep 0.1
done

"$@"
