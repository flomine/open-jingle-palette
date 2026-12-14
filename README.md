# Open Jingle Palette

English | [Français](README.fr.md)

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

## Highlights

- Palettes of 30 large buttons, plus **hot jingles** always on screen
- Instant start, almost any audio format, sounds keep playing across palettes
- **Auto mix**, **auto repeat** and **touch play**, globally or per button
- Per-button effects heard live: volume, 7-band equalizer, reverb, tempo and pitch
- **Time announce**, network streams, countdown with end warning, peak meter
- **MIDI control**, keyboard shortcuts, auxiliary output for a streaming encoder
- Imports Jingle Palette palettes as they are; English and French

See the [full list of features and keyboard shortcuts](docs/FEATURES.md).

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

Translations of the interface live in `translations/`. To add a language, add a `.ts`
file to the `qt_add_translations` call in `CMakeLists.txt`, run
`cmake --build build --target openjp_lupdate` and translate the file with Qt Linguist.

The documentation exists in English and French. English is the reference: a file
`NAME.md` has its French translation in `NAME.fr.md`, and both are updated in the same
commit.

## License

Open Jingle Palette is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 2 of the License, or (at your option) any later version.
See [LICENSE](LICENSE).

miniaudio is dual-licensed under the public domain (Unlicense) and MIT-0.
FFmpeg and SoundTouch are used as libraries under the GNU LGPL; RtMidi is under
a MIT-style license.
