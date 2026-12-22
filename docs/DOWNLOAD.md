# Download

English | [Français](DOWNLOAD.fr.md) | [Español](DOWNLOAD.es.md) | [Português (Brasil)](DOWNLOAD.pt.md)

Open Jingle Palette is free software (GNU GPL). Download the latest version from the
**[releases page](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Installer**: `OpenJinglePalette-<version>-setup.exe`. Run it and follow the steps;
  Open Jingle Palette then appears in the Start menu.
- **Portable version**: `OpenJinglePalette-<version>-windows-x64.zip`. Unzip it anywhere
  (even on a USB stick) and run `openjp.exe`.

### Windows warning

The Windows files are not signed yet, so Windows SmartScreen may show a warning the first
time: click *More info*, then *Run anyway*. This is usual for a young open source
program that has not been downloaded much yet.

The files are built from the public source code by
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), so the build can
be checked.

## macOS (beta)

macOS is the only platform that is still in beta: it is built automatically but has had
little testing on real Macs. **Testers are wanted**: tell us on the
[issue tracker](https://github.com/flomine/open-jingle-palette/issues) whether it starts,
plays sound, and answers a MIDI controller, and attach the log (see the *Reporting a
problem* section of the manual).

Download `OpenJinglePalette-<version>-macos-arm64-beta.dmg` (Apple silicon, macOS 14 or
later), open it and drag *Open Jingle Palette* to *Applications*.

### macOS warning

The app is not signed by Apple, so macOS refuses to open it with a double-click the first
time. Right-click (or Control-click) the app, choose *Open*, then confirm. If macOS says
the app is damaged, run `xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"`
in the Terminal. Macs with an Intel processor are not covered yet: build from the source
code (see [Building from source](BUILDING.md)).

## Linux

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

## From the source code

See [Building from source](BUILDING.md).
