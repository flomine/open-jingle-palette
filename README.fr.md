<!-- Traduction de README.md : garder les deux fichiers à jour dans le même commit. -->

# Open Jingle Palette

[English](README.md) | Français

Un cartoucheur instantané pour les studios de radio, sous **Linux et Windows**.

Open Jingle Palette joue jingles, fonds sonores et bruitages d'une simple touche.
Les jingles sont rangés dans des palettes de 30 grands boutons, aussi pratiques à la
souris qu'au clavier ou sur un écran tactile.

C'est une réécriture libre en C++/Qt de [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
un programme Visual Basic 6 pour Windows dont le code source a été publié sous licence GNU GPL.
Les palettes créées avec Jingle Palette s'importent telles quelles.

![Open Jingle Palette](docs/screenshot.png)

La suite (projets, conduite son, sons liés, déclenchement par les comédiens pour le
théâtre) est décrite dans la [feuille de route](docs/ROADMAP.fr.md).

## Points forts

- Palettes de 30 grands boutons, plus des **jingles permanents** toujours à l'écran
- Démarrage instantané, presque tous les formats audio, les sons continuent quand on change de palette
- **Mixage auto**, **relance auto** et **lecture maintenue**, pour tous les boutons ou bouton par bouton
- Effets par bouton, entendus en direct : volume, égaliseur 7 bandes, réverbération, tempo et hauteur
- **Top horaire**, flux réseau, compte à rebours avec alerte de fin, VU-mètre
- **Pilotage MIDI**, raccourcis clavier, sortie auxiliaire pour un encodeur de diffusion
- Importe les palettes de Jingle Palette telles quelles ; interface en français et en anglais

Voir la [liste complète des fonctions et des raccourcis clavier](docs/FEATURES.fr.md).

## Importer depuis Jingle Palette

Cliquez sur **Importer…** dans l'onglet *Palettes* et choisissez le fichier `palette.ini`
du dossier de Jingle Palette. Toutes les palettes sont ajoutées avec leurs boutons,
leurs volumes et leurs boucles. Les chemins relatifs partent du dossier du fichier INI ;
les chemins Windows absolus qui n'existent pas sur cet ordinateur sont recherchés à côté
du fichier INI. Copier tout le dossier de Jingle Palette (avec ses sons) suffit donc
en général.

## Compilation

Il faut un compilateur C++17, CMake 3.21 ou plus récent, Qt 6.2 ou plus récent (Widgets
et outils Linguist), les bibliothèques FFmpeg (libavformat, libavcodec, libavutil,
libswresample) et [SoundTouch](https://www.surina.net/soundtouch/).
[RtMidi](https://www.music.mcgill.ca/~gary/rtmidi/) est facultatif : sans lui, le pilotage
MIDI n'est pas compilé. [miniaudio](https://miniaud.io) est fourni dans `third_party/`.

### Linux

Debian / Ubuntu :

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl1-mesa-dev \
    libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libsoundtouch-dev librtmidi-dev
```

Arch Linux :

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-tools qt6-svg ffmpeg soundtouch rtmidi
```

Fedora :

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qttools-devel \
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

### Windows

Chaque release propose des fichiers prêts à l'emploi : un installeur
(`OpenJinglePalette-<version>-setup.exe`) et un zip portable. L'installeur n'est pas
encore signé, Windows SmartScreen peut donc afficher un avertissement : choisissez
*Informations complémentaires*, puis *Exécuter quand même*.

Pour compiler vous-même, le plus simple est [MSYS2](https://www.msys2.org) avec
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

## Emplacement des données

| Quoi          | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Palettes      | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Réglages      | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registre, `HKCU\Software\OpenJinglePalette`     |

Le fichier des palettes est en JSON lisible et il est réécrit de façon sûre après chaque
modification.

## Traduction

Les traductions de l'interface se trouvent dans `translations/`. Pour ajouter une langue,
ajoutez un fichier `.ts` à l'appel `qt_add_translations` de `CMakeLists.txt`, lancez
`cmake --build build --target openjp_lupdate` et traduisez le fichier avec Qt Linguist.

La documentation existe en anglais et en français. L'anglais fait foi : un fichier
`NOM.md` a sa traduction française dans `NOM.fr.md`, et les deux sont mis à jour dans le
même commit.

## Licence

Open Jingle Palette est un logiciel libre : vous pouvez le redistribuer et/ou le modifier
selon les termes de la licence publique générale GNU publiée par la Free Software
Foundation, soit la version 2 de la licence, soit (à votre choix) toute version
ultérieure. Voir [LICENSE](LICENSE).

miniaudio est sous double licence : domaine public (Unlicense) et MIT-0.
FFmpeg et SoundTouch sont utilisés comme bibliothèques sous licence GNU LGPL ; RtMidi est
sous une licence de type MIT.
