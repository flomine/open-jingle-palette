<!-- Traducción de BUILDING.md: mantener los archivos al día en el mismo commit. -->

# Compilación desde el código fuente

[English](BUILDING.md) | [Français](BUILDING.fr.md) | Español | [Português (Brasil)](BUILDING.pt.md)

La mayoría de los usuarios no necesita esta página: hay versiones ya preparadas en la
[página de versiones](https://github.com/flomine/open-jingle-palette/releases). Estas
instrucciones son para desarrolladores, empaquetadores y personas que quieran probar el código más reciente.

## Requisitos

Necesita un compilador de C++17, CMake 3.21 o posterior, Qt 6.2 o posterior (Widgets y las
herramientas Linguist), las bibliotecas de FFmpeg (libavformat, libavcodec, libavutil,
libswresample) y [SoundTouch](https://www.surina.net/soundtouch/).
[RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) es opcional: sin ella, el control MIDI
se omite. [miniaudio](https://miniaud.io) está incluido en `third_party/`.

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

Después:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # opcional
sudo cmake --install build      # instala openjp, su icono y su entrada de escritorio
```

Para crear en su lugar un AppImage portátil, ejecute `packaging/build-appimage.sh` (descarga
[linuxdeploy](https://github.com/linuxdeploy/linuxdeploy)). GitHub Actions crea uno en
cada push. Al subir una etiqueta `v*` (por ejemplo `v1.0.0-beta.1`) se publica una versión con el
AppImage y un zip de la versión de Windows adjuntos.

Para crear un Flatpak (el formato de Flathub), ejecute `packaging/flatpak/build-flatpak.sh`:
compila el árbol de trabajo con el runtime de KDE, lo instala para el usuario actual y ejecuta las
comprobaciones de Flathub sobre el manifiesto y sobre el archivo appstream. Necesita `flatpak` y los
paquetes que se indican al principio del script. `packaging/flatpak/prepare-flathub.sh <etiqueta>`
escribe el manifiesto que hay que enviar para una versión. `packaging/flatpak/build-bundle.sh <versión> <carpeta>`
crea el `.flatpak` de un solo archivo que la CI adjunta a las versiones.

## Windows

La forma más sencilla es [MSYS2](https://www.msys2.org) con el entorno UCRT64:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,pkgconf,qt6-base,qt6-tools,qt6-svg,qt6-translations,ffmpeg,soundtouch,rtmidi}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt6 build/openjp.exe
```

Cada push a GitHub también genera una carpeta de Windows lista para ejecutar (vea la pestaña *Actions*),
y las versiones la incluyen como zip y como instalador creado con
[Inno Setup](https://jrsoftware.org/isinfo.php) (`packaging/windows/openjp.iss`).

## macOS (beta)

Con [Homebrew](https://brew.sh):

```sh
brew install cmake ninja qt pkgconf ffmpeg sound-touch rtmidi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
sh packaging/macos/build-dmg.sh build <versión> dist   # opcional: crea el .dmg
```

Cada push a GitHub también genera la imagen de disco (vea la pestaña *Actions*) y las versiones
la adjuntan. Esta compilación nunca hace fallar el conjunto: la compatibilidad con macOS está en beta y se ha
probado poco en Mac reales, así que buscamos probadores.

## Traducir

La interfaz existe en inglés (los textos originales), francés, italiano, español, alemán,
griego, húngaro y portugués de Brasil. Las traducciones están en `translations/`, un archivo `.ts` por idioma
(`openjp_fr.ts`, `openjp_it.ts`, `openjp_es.ts`, `openjp_de.ts`, `openjp_el.ts`, `openjp_hu.ts`, `openjp_pt_BR.ts`). Cada
texto nuevo de la interfaz debe traducirse en todos ellos. Para añadir un idioma, añada un archivo `.ts`
a la llamada `qt_add_translations` de `CMakeLists.txt`, ejecute
`cmake --build build --target openjp_lupdate` y traduzca el archivo con Qt Linguist. Después añada el idioma a la lista de
`src/ui/SettingsDialog.cpp` y a la documentación de los ajustes.

La documentación existe en inglés, francés, español y portugués de Brasil. El inglés es la referencia: un archivo
`NOMBRE.md` tiene su traducción al francés en `NOMBRE.fr.md`, al español en `NOMBRE.es.md` y al portugués en `NOMBRE.pt.md`, y todos se actualizan en el mismo
commit.

## Pruebas y publicación

```sh
ctest --test-dir build --output-on-failure           # todo lo que no necesita hardware
tools/testing/with-virtual-cards.sh build/tests/tst_devices   # PulseAudio, tarjetas de sonido virtuales
python3 tools/check_release.py --tag vX.Y.Z          # antes de publicar una versión
build/openjp --self-test                             # también en un paquete instalado
```

En GitHub, cada paquete se arranca con `--self-test` en una máquina limpia, y una etiqueta
`v*` solo publica una versión si todo pasa. `tools/testing/with-virtual-cards.sh` usa un
servidor de sonido privado: el sonido del ordenador no se toca.

El procedimiento completo antes de una versión está en [RELEASING.es.md](RELEASING.es.md).
