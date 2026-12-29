<!-- Traduction de BUILDING.md : garder les deux fichiers à jour dans le même commit. -->

# Compiler depuis les sources

[English](BUILDING.md) | Français | [Español](BUILDING.es.md) | [Português (Brasil)](BUILDING.pt.md)

La plupart des utilisateurs n'ont pas besoin de cette page : des versions prêtes à
l'emploi sont disponibles sur la [page des versions](https://github.com/flomine/open-jingle-palette/releases).
Ces instructions s'adressent aux développeurs, aux empaqueteurs et à ceux qui veulent
essayer le code le plus récent.

## Prérequis

Il faut un compilateur C++17, CMake 3.21 ou plus récent, Qt 6.2 ou plus récent (Widgets
et outils Linguist), les bibliothèques FFmpeg (libavformat, libavcodec, libavutil,
libswresample) et [SoundTouch](https://www.surina.net/soundtouch/).
[RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) est facultatif : sans lui, le pilotage
MIDI n'est pas compilé. [miniaudio](https://miniaud.io) est fourni dans `third_party/`.

## Linux

Debian / Ubuntu :

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools qt6-svg-dev libgl1-mesa-dev \
    libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libsoundtouch-dev librtmidi-dev
```

Arch Linux :

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-tools qt6-svg ffmpeg soundtouch rtmidi
```

Fedora :

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel qt6-qtsvg-devel \
    ffmpeg-free-devel soundtouch-devel rtmidi-devel
```

Puis :

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # facultatif
sudo cmake --install build      # installe openjp, son icône et son raccourci
```

Pour obtenir plutôt une AppImage portable, lancez `packaging/build-appimage.sh` (il
télécharge [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy)). GitHub Actions en
produit une à chaque envoi. Pousser un tag `v*` (par exemple `v1.0.0-beta.1`) publie une
release avec l'AppImage et la version Windows en pièces jointes.

Pour fabriquer un Flatpak (le format de Flathub), lancez `packaging/flatpak/build-flatpak.sh` :
il compile l'arbre de travail avec l'environnement KDE, l'installe pour l'utilisateur
courant et lance les vérifications de Flathub sur le manifeste et sur le fichier appstream.
Il faut `flatpak` et les paquets listés en haut du script.
`packaging/flatpak/prepare-flathub.sh <tag>` écrit le manifeste à soumettre pour une version. `packaging/flatpak/build-bundle.sh <version> <dossier>`
fabrique le fichier `.flatpak` unique que la CI joint aux releases.

## Windows

Le plus simple est [MSYS2](https://www.msys2.org) avec
l'environnement UCRT64 :

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{toolchain,cmake,ninja,pkgconf,qt6-base,qt6-tools,qt6-svg,qt6-translations,ffmpeg,soundtouch,rtmidi}
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt6 build/openjp.exe
```

Chaque envoi sur GitHub produit aussi un dossier Windows prêt à l'emploi (onglet
*Actions*), et les releases le proposent en zip et en installeur réalisé avec
[Inno Setup](https://jrsoftware.org/isinfo.php) (`packaging/windows/openjp.iss`).

## macOS (bêta)

Avec [Homebrew](https://brew.sh) :

```sh
brew install cmake ninja qt pkgconf ffmpeg sound-touch rtmidi
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
sh packaging/macos/build-dmg.sh build <version> dist   # facultatif : crée le .dmg
```

Chaque envoi sur GitHub produit aussi l'image disque (onglet *Actions*) et les releases la
joignent. Cette compilation ne fait jamais échouer l'ensemble : la prise en charge de macOS
est en bêta et a été peu testée sur de vrais Mac : des testeurs sont recherchés.

## Traduction

L'interface existe en anglais (les textes d'origine), français, italien, espagnol,
allemand, grec, hongrois et portugais du Brésil. Les traductions se trouvent dans `translations/`, un fichier `.ts` par
langue (`openjp_fr.ts`, `openjp_it.ts`, `openjp_es.ts`, `openjp_de.ts`, `openjp_el.ts`, `openjp_hu.ts`, `openjp_pt_BR.ts`).
Chaque nouveau texte de l'interface doit être traduit dans tous. Pour ajouter une langue,
ajoutez un fichier `.ts` à l'appel `qt_add_translations` de `CMakeLists.txt`, lancez
`cmake --build build --target openjp_lupdate` et traduisez le fichier avec Qt Linguist. Ajoutez ensuite la langue à la liste de
`src/ui/SettingsDialog.cpp` et à la documentation des réglages.

La documentation existe en anglais, en français, en espagnol et en portugais du Brésil. L'anglais fait foi : un fichier
`NOM.md` a ses traductions dans `NOM.fr.md`, `NOM.es.md` et `NOM.pt.md`, et tous sont mis à jour dans le
même commit.

## Tests et publication

```sh
ctest --test-dir build --output-on-failure           # tout ce qui n'a pas besoin de matériel
tools/testing/with-virtual-cards.sh build/tests/tst_devices   # PulseAudio, cartes son virtuelles
python3 tools/check_release.py --tag vX.Y.Z          # avant de publier une version
build/openjp --self-test                             # aussi sur un paquet installé
```

Sur GitHub, chaque paquet est lancé avec `--self-test` sur une machine propre, et un tag `v*`
ne publie une version que si tout réussit. `tools/testing/with-virtual-cards.sh` utilise un
serveur audio privé : le son de l'ordinateur n'est pas touché.

La procédure complète avant une version est dans [RELEASING.fr.md](RELEASING.fr.md).
