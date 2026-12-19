# Download

English | [Français](DOWNLOAD.fr.md)

Open Jingle Palette is free software (GNU GPL). Download the latest version from the
**[releases page](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Installer**: `OpenJinglePalette-<version>-setup.exe`. Run it and follow the steps;
  Open Jingle Palette then appears in the Start menu.
- **Portable version**: `OpenJinglePalette-<version>-windows-x64.zip`. Unzip it anywhere
  (even on a USB stick) and run `openjp.exe`.

### Code signing

Free code signing for the Windows version is being set up with the
[SignPath Foundation](https://signpath.org), which provides certificates to open source
projects, using [SignPath.io](https://signpath.io). The application to the SignPath
Foundation is in progress. Until the Windows files are signed, SmartScreen may show a
warning: click *More info*, then *Run anyway*.

The Windows files are built from the public source code by
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), so the build can
be checked.

## Linux

Download `OpenJinglePalette-<version>-x86_64.AppImage`, make it executable and run it:

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

The AppImage works on recent distributions (2024 and later). Packages for Arch Linux
(AUR) and Flathub are planned.

## From the source code

See [Building from source](BUILDING.md).
