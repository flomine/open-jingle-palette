# Open Jingle Palette

English | [Français](README.fr.md) | [Español](README.es.md) | [Português (Brasil)](README.pt.md)

[![Build](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml/badge.svg)](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/flomine/open-jingle-palette)](https://github.com/flomine/open-jingle-palette/releases/latest)
[![License: GPL v3](https://img.shields.io/badge/license-GPL%20v3-blue)](LICENSE)
![Platforms: Linux, Windows and macOS (beta)](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS%20(beta)-lightgrey)
![8 languages](https://img.shields.io/badge/languages-8-green)
[![Website](https://img.shields.io/badge/website-manual%20and%20downloads-orange)](https://flomine.github.io/open-jingle-palette/)

**Website and user manual: <https://flomine.github.io/open-jingle-palette/>**

An instant sound player ("cart machine") for **Linux and Windows** (and macOS, in beta): jingles, beds,
sound effects and music, each started at a single touch.

Sounds are organised in palettes of large buttons that work equally well with a mouse,
a keyboard, a touch screen or a MIDI controller.

![Open Jingle Palette](docs/images/screenshot-dark.png)

## Who is it for?

- **Radio studios**: jingles, beds and liners on air, time announce, auto mix between
  jingles, streaming encoder output
- **Theatre and live shows**: sound effects and ambiences cued from the wings, with
  instant start, fades, loops and per-sound effects; a cue list run with one GO
  button and linked sounds are there, [actor-triggered sounds](docs/ROADMAP.md) are on the way
- **Events, sports, schools, podcasts and quizzes**: walk-on music, applause, buzzers,
  stingers…

It is a free C++/Qt rewrite of [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
a Visual Basic 6 program for Windows whose source code was published under the GNU GPL.
Palettes made with Jingle Palette can be imported as they are.

## Highlights

- Palettes of 1 to 12 rows of large buttons (5 rows of 6 by default; copy, paste and move buttons), plus **hot jingles** always on screen
- Instant start, almost any audio format, sounds keep playing across palettes
- **Auto mix**, **auto repeat** and **touch play**, globally or per button
- Per-button effects heard live: volume, 7-band equalizer, filters, echo, reverb, compressor, distortion, presets, tempo and pitch
- **Cue list** run with one GO button, **linked sounds** started by one press, one **project** file per show with its sounds
- For the stage: parts of a sound repeated until a cue, markers that fire cues, playlists and random draws on one button, a full-screen cue view
- **Several outputs** with **pre-listening** on headphones
- **Time announce**, network streams, seven-segment countdown with end warning, spectrum bars, peak meter
- **Only what you need**: the parts of the program you do not use can be hidden in the settings
- **MIDI control**, keyboard shortcuts, auxiliary output for a streaming encoder
- Imports Jingle Palette palettes as they are; interface in English, French, Italian, Spanish, German, Greek, Hungarian and Brazilian Portuguese

A light colour scheme is available too:

![Open Jingle Palette, light colour scheme](docs/images/screenshot-light.png)

Learn how to use it in the [illustrated user manual](docs/manual/README.md), see the
[full list of features and keyboard shortcuts](docs/FEATURES.md) and what comes next in
the [roadmap](docs/ROADMAP.md).

## Installation

Download the latest version from the
**[releases page](https://github.com/flomine/open-jingle-palette/releases)** (see also the
[download page](docs/DOWNLOAD.md)).

### Windows

- **Installer**: `OpenJinglePalette-<version>-setup.exe`. Run it and follow the steps;
  Open Jingle Palette then appears in the Start menu.
- **Portable version**: `OpenJinglePalette-<version>-windows-x64.zip`. Unzip it
  anywhere (even on a USB stick) and run `openjp.exe`.

The installer is not signed yet, so Windows SmartScreen may show a warning: click
*More info*, then *Run anyway*.

### macOS (beta)

macOS is the only platform that is still in beta: it is built automatically but has had
little testing on real Macs, so **testers are wanted**: tell us on the
[issue tracker](https://github.com/flomine/open-jingle-palette/issues) whether it starts, plays
sound and answers a MIDI controller. Download `OpenJinglePalette-<version>-macos-arm64-beta.dmg`
(Apple silicon, macOS 14 or later), open it and drag *Open Jingle Palette* to
*Applications*. The app is not signed by Apple, so the first time, right-click it, choose
*Open*, then confirm. Reports of problems are welcome.

### Linux

Download `OpenJinglePalette-<version>-x86_64.AppImage`, make it executable and run it:

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

The AppImage works on recent distributions (2024 and later). Packages for Arch Linux
(AUR) and Flathub are planned.

Or download the **Flatpak**, `OpenJinglePalette-<version>-x86_64.flatpak`, and install it
with a double-click in your software centre, or with:

```sh
flatpak install OpenJinglePalette-*.flatpak
flatpak run io.github.flomine.open-jingle-palette
```

It needs Flatpak and the Flathub repository (most distributions have them; it fetches the
KDE runtime it needs by itself). The app runs in a sandbox that can reach your home folder,
`/media` and `/run/media`. There is no automatic update: download the new file for each
version.

To build the program yourself, see [Building from source](docs/BUILDING.md).

## Importing from Jingle Palette

Click **Import…** in the *Palettes* tab and choose the `palette.ini` file found in
the Jingle Palette folder. All palettes are added with their buttons, volumes and
loops. Relative paths are resolved from the folder of the INI file; absolute Windows
paths that do not exist on this computer are looked up next to the INI file, so
copying the whole Jingle Palette folder (with its sounds) is usually enough.

## Where the data is stored

| What          | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Palettes      | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Settings      | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registry, `HKCU\Software\OpenJinglePalette`     |

The palette file is plain JSON and is written atomically after every change.

## Bugs and ideas

Found a bug, or missing a feature for your studio or your show? Please open an
[issue](https://github.com/flomine/open-jingle-palette/issues) — in English or in
French:

- [Report a bug](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml):
  say what you did, what happened and what you expected, with your version of Open
  Jingle Palette and of your system
- [Suggest a feature](https://github.com/flomine/open-jingle-palette/issues/new?template=feature_request.yml):
  describe how you would use it (on air, during a show…)

Before opening a new issue, check whether it is already listed or planned in the
[roadmap](docs/ROADMAP.md).

For a question, to show how you use the program, or to talk about an idea before it becomes a
feature request, use the [Discussions](https://github.com/flomine/open-jingle-palette/discussions).

## Contributing

Contributions are welcome: code, translations, documentation and testing on your own
hardware. See [Building from source](docs/BUILDING.md) to get started.

## License

Open Jingle Palette is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.
See [LICENSE](LICENSE).

miniaudio is dual-licensed under the public domain (Unlicense) and MIT-0.
FFmpeg and SoundTouch are used as libraries under the GNU LGPL; RtMidi is under
a MIT-style license.
