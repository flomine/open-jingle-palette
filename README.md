# Open Jingle Palette

An instant jingle player ("cart machine") for radio studios, for **Linux and Windows**.

Open Jingle Palette plays jingles, beds and sound effects at a single touch.
Jingles are organised in palettes of 30 large buttons that work equally well
with a mouse, a keyboard or a touch screen.

It is a free C++/Qt rewrite of [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
a Visual Basic 6 program for Windows whose source code was published under the GNU GPL.
Palettes made with Jingle Palette can be imported as they are.

![Open Jingle Palette](docs/screenshot.png)

What comes next — projects, cue lists, linked sounds, actor triggers for the theatre —
is described in the [roadmap](docs/ROADMAP.md).

## Features

- Palettes of 30 jingles, as many palettes as you like, switched with one click
- **Hot jingles**: one or two rows of buttons that stay available whatever the palette
- Instant start: the start of every button is kept ready in memory, so the sound starts the moment you press it
- Plays almost any audio format through FFmpeg: MP3, MP2, MP1, OGG/Vorbis, Opus,
  FLAC, WAV, AIFF, M4A/AAC, WMA, tracker modules and more
- **Auto mix**: starting a jingle fades out the ones already playing
- **Auto repeat**: pressing a playing button restarts it instead of stopping it
- **Touch play**: the jingle plays only while the button is held down
- Loop, individual volume and start position (cue point) for each button, pause and
  resume from the button menu
- Effects for each button, heard live while adjusting them: volume and a 7-band
  graphic equalizer (63 Hz to 16 kHz, ±12 dB), a reverb (amount, room size, damping),
  and tempo, pitch and rate changes; countdowns show the real remaining time
- Custom label and colour for each button; choice of the label font and size, of the
  button numbers and of the jingle lengths shown on the buttons
- Play mode for each button: follow the main buttons, press again to stop, press again
  to restart, or play while held down; a button can also be protected so that it keeps
  playing when pressed again or when auto mix starts another jingle
- **Time announce**: plays a time signal at a chosen minute and second, optionally
  followed by a jingle, once or every hour; can fade out the network stream first
- Playback of Internet radio and network streams (HTTP, HTTPS, Icecast, Shoutcast…)
- Large display with the remaining time of the jingle on air, a configurable
  end-of-jingle warning, the time, the date and the week number
- Stereo peak meter
- **MIDI control**: play the buttons and hot jingles, stop all, change palette or toggle
  the modes from a MIDI keyboard, pad controller or mixing console, set up by learning;
  pads held down work with touch play, and program changes can select the palette
- Drag and drop audio files onto the buttons (several files fill the next free buttons)
- Import of `palette.ini` files from Jingle Palette, with automatic conversion of
  Windows paths and lookup of moved files
- Export and import of all palettes as a JSON backup
- Choice of the audio output device; keeps running without a sound card
- **Auxiliary output**: a copy of the jingles on a second device, with its own level and
  unaffected by the main volume, for example to feed a streaming encoder through a
  virtual audio cable
- Check for a new version from the About dialog, or at startup if enabled
- English and French interface

## Keyboard shortcuts

| Key                  | Action                                               |
|----------------------|------------------------------------------------------|
| Space / Enter        | Press the focused button (Tab moves between buttons) |
| Esc                  | Stop all jingles                                     |
| M                    | Auto mix on/off                                      |
| R                    | Auto repeat on/off                                   |
| H                    | Touch play on/off                                    |
| A                    | Assign mode: click a button to choose its file       |
| E                    | New palette                                          |
| N                    | Time announce on/off                                 |
| C                    | Pick the jingle played after the time signal         |
| L                    | Go to the stream address                             |
| Page Up / Page Down  | Previous / next palette                              |

Right-click a button (or press the Menu key) for its own menu: play, pause,
assign a file, label, colour, volume and effects, start position, loop, play mode, use after the time signal, clear.

## Importing from Jingle Palette

Click **Import…** in the *Palettes* tab and choose the `palette.ini` file found in
the Jingle Palette folder. All palettes are added with their buttons, volumes and
loops. Relative paths are resolved from the folder of the INI file; absolute Windows
paths that do not exist on this computer are looked up next to the INI file, so
copying the whole Jingle Palette folder (with its sounds) is usually enough.

## Building

Requirements: a C++17 compiler, CMake 3.21 or later, Qt 6.2 or later (Widgets and
Linguist tools), the FFmpeg libraries (libavformat, libavcodec, libavutil,
libswresample) and [SoundTouch](https://www.surina.net/soundtouch/).
[RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) is optional: without it, MIDI control
is left out. [miniaudio](https://miniaud.io) is included in `third_party/`.

### Linux

Debian / Ubuntu:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl1-mesa-dev \
    libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libsoundtouch-dev librtmidi-dev
```

Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-tools qt6-svg ffmpeg soundtouch rtmidi
```

Fedora:

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel \
    ffmpeg-free-devel soundtouch-devel rtmidi-devel
```

Then:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # optional
sudo cmake --install build      # installs openjp, its icon and desktop entry
```

To make a portable AppImage instead, run `packaging/build-appimage.sh` (it downloads
[linuxdeploy](https://github.com/linuxdeploy/linuxdeploy)). GitHub Actions builds one on
every push. Pushing a `v*` tag (for example `v1.0.0-beta.1`) publishes a release with the
AppImage and a zip of the Windows version attached.

### Windows

Ready-made downloads are attached to each release: an installer
(`OpenJinglePalette-<version>-setup.exe`) and a portable zip. The installer is not
signed yet, so Windows SmartScreen may warn about it: choose *More info*, then
*Run anyway*.

To build it yourself, the simplest way is [MSYS2](https://www.msys2.org) with the UCRT64 environment:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,pkgconf,qt6-base,qt6-tools,qt6-svg,qt6-translations,ffmpeg,soundtouch,rtmidi}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt6 build/openjp.exe
```

Every push to GitHub also builds a ready-to-run Windows folder (see the *Actions* tab),
and releases include it as a zip and as an installer made with
[Inno Setup](https://jrsoftware.org/isinfo.php) (`packaging/windows/openjp.iss`).

## Where the data is stored

| What          | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Palettes      | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Settings      | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registry, `HKCU\Software\OpenJinglePalette`     |

The palette file is plain JSON and is written atomically after every change.

## Translating

Translations live in `translations/`. To add a language, add a `.ts` file to the
`qt_add_translations` call in `CMakeLists.txt`, run `cmake --build build --target openjp_lupdate`
and translate the file with Qt Linguist.

## License

Open Jingle Palette is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 2 of the License, or (at your option) any later version.
See [LICENSE](LICENSE).

miniaudio is dual-licensed under the public domain (Unlicense) and MIT-0.
FFmpeg and SoundTouch are used as libraries under the GNU LGPL; RtMidi is under
a MIT-style license.
