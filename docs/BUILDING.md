# Building from source

English | [Français](BUILDING.fr.md) | [Español](BUILDING.es.md) | [Português (Brasil)](BUILDING.pt.md)

Most users do not need this page: ready-made versions are available on the
[releases page](https://github.com/flomine/open-jingle-palette/releases). These
instructions are for developers, packagers and people who want to try the latest code.

## Requirements

You need a C++17 compiler, CMake 3.21 or later, Qt 6.2 or later (Widgets and
Linguist tools), the FFmpeg libraries (libavformat, libavcodec, libavutil,
libswresample) and [SoundTouch](https://www.surina.net/soundtouch/).
[RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) is optional: without it, MIDI control
is left out. [miniaudio](https://miniaud.io) is included in `third_party/`.

## Linux

Debian / Ubuntu:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools qt6-svg-dev libgl1-mesa-dev \
    libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libsoundtouch-dev librtmidi-dev
```

Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-tools qt6-svg ffmpeg soundtouch rtmidi
```

Fedora:

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel qt6-qtsvg-devel \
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

To make a Flatpak (the format of Flathub), run `packaging/flatpak/build-flatpak.sh`: it
builds the working tree with the KDE runtime, installs it for the current user and runs the
checks of Flathub on the manifest and on the appstream file. It needs `flatpak` and the
packages listed at the top of the script. `packaging/flatpak/prepare-flathub.sh <tag>`
writes the manifest to submit for a release. `packaging/flatpak/build-bundle.sh <version> <folder>`
makes the single-file `.flatpak` that the CI attaches to releases.

## Windows

The simplest way is [MSYS2](https://www.msys2.org) with the UCRT64 environment:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,pkgconf,qt6-base,qt6-tools,qt6-svg,qt6-translations,ffmpeg,soundtouch,rtmidi}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt6 build/openjp.exe
```

Every push to GitHub also builds a ready-to-run Windows folder (see the *Actions* tab),
and releases include it as a zip and as an installer made with
[Inno Setup](https://jrsoftware.org/isinfo.php) (`packaging/windows/openjp.iss`).

## macOS (beta)

With [Homebrew](https://brew.sh):

```sh
brew install cmake ninja qt pkgconf ffmpeg sound-touch rtmidi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
sh packaging/macos/build-dmg.sh build <version> dist   # optional: makes the .dmg
```

Every push to GitHub also builds the disk image (see the *Actions* tab) and releases attach
it. This build never makes the whole build fail: macOS support is in beta and has had
little testing on real Macs, so testers are wanted.

## Translating

The interface exists in English (the source texts), French, Italian, Spanish, German,
Greek, Hungarian and Brazilian Portuguese. Translations live in `translations/`, one `.ts` file per language
(`openjp_fr.ts`, `openjp_it.ts`, `openjp_es.ts`, `openjp_de.ts`, `openjp_el.ts`, `openjp_hu.ts`, `openjp_pt_BR.ts`). Every
new text of the interface has to be translated in all of them. To add a language, add a `.ts`
file to the `qt_add_translations` call in `CMakeLists.txt`, run
`cmake --build build --target openjp_lupdate` and translate the file with Qt Linguist. Then add the language to the list in
`src/ui/SettingsDialog.cpp` and to the documentation of the settings.

The documentation exists in English, French, Spanish and Brazilian Portuguese. English is the reference: a file
`NAME.md` has its translations in `NAME.fr.md`, `NAME.es.md` and `NAME.pt.md`, and all are updated in the same
commit.

## Tests and releases

```sh
ctest --test-dir build --output-on-failure           # everything that needs no hardware
tools/testing/with-virtual-cards.sh build/tests/tst_devices   # PulseAudio, virtual sound cards
python3 tools/check_release.py --tag vX.Y.Z          # before publishing a version
build/openjp --self-test                             # also on an installed package
```

On GitHub, every package is started with `--self-test` on a clean machine, and a `v*` tag
only publishes a release when all of this passes. `tools/testing/with-virtual-cards.sh` uses a
private sound server: the sound of the computer is not touched.

The whole procedure before a release is in [RELEASING.md](RELEASING.md).
