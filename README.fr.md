<!-- Traduction de README.md : garder les deux fichiers à jour dans le même commit. -->

# Open Jingle Palette

[English](README.md) | Français | [Español](README.es.md) | [Português (Brasil)](README.pt.md)

[![Build](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml/badge.svg)](https://github.com/flomine/open-jingle-palette/actions/workflows/build.yml)
[![Dernière version](https://img.shields.io/github/v/release/flomine/open-jingle-palette)](https://github.com/flomine/open-jingle-palette/releases/latest)
[![Licence : GPL v3](https://img.shields.io/badge/licence-GPL%20v3-blue)](LICENSE)
![Plateformes : Linux, Windows et macOS (bêta)](https://img.shields.io/badge/plateformes-Linux%20%7C%20Windows%20%7C%20macOS%20(b%C3%AAta)-lightgrey)
![8 langues](https://img.shields.io/badge/langues-8-green)
[![Site web](https://img.shields.io/badge/site%20web-mode%20d'emploi-orange)](https://flomine.github.io/open-jingle-palette/fr/)

**Site web et mode d'emploi : <https://flomine.github.io/open-jingle-palette/fr/>**

Un lecteur de sons instantané (« cartoucheur ») pour **Linux et Windows** (et macOS, en bêta) : jingles,
fonds sonores, bruitages et musiques, chacun lancé d'une simple touche.

Les sons sont rangés dans des palettes de grands boutons, aussi pratiques à la souris
qu'au clavier, sur un écran tactile ou avec un contrôleur MIDI.

![Open Jingle Palette](docs/images/screenshot-dark.fr.png)

## Pour qui ?

- **Studios de radio** : jingles, fonds et virgules à l'antenne, top horaire, mixage
  automatique entre jingles, sortie vers un encodeur de diffusion
- **Théâtre et spectacle vivant** : bruitages et ambiances envoyés depuis la régie, avec
  démarrage instantané, fondus, boucles et effets par son ; une conduite pilotée par un
  bouton GO et les sons liés sont là, le [déclenchement par les comédiens](docs/ROADMAP.fr.md)
  est en préparation
- **Événements, sport, écoles, podcasts et quiz** : musiques d'entrée, applaudissements,
  buzzers, ponctuations…

C'est une réécriture libre en C++/Qt de [Jingle Palette](https://github.com/nagyrobi/Jingle_Palette) 4.4.5,
un programme Visual Basic 6 pour Windows dont le code source a été publié sous licence GNU GPL.
Les palettes créées avec Jingle Palette s'importent telles quelles.

## Points forts

- Palettes de 1 à 12 rangées de grands boutons (5 rangées de 6 par défaut ; copier, coller et déplacer les boutons), plus des **jingles permanents** toujours à l'écran
- Démarrage instantané, presque tous les formats audio, les sons continuent quand on change de palette
- **Mixage auto**, **relance auto** et **lecture maintenue**, pour tous les boutons ou bouton par bouton
- Effets par bouton, entendus en direct : volume, égaliseur 7 bandes, filtres, écho, réverbération, compresseur, distorsion, préréglages, tempo et hauteur
- **Conduite** menée avec un bouton GO, **sons liés** lancés d'un seul appui, un fichier de **projet** par spectacle avec ses sons
- Pour la scène : partie d'un son répétée jusqu'à un repère, marqueurs qui déclenchent des repères, listes de lecture et tirage au sort sur un bouton, conduite en plein écran
- **Plusieurs sorties**, avec **pré-écoute** au casque
- **Top horaire**, flux réseau, compte à rebours à sept segments avec alerte de fin, barres de spectre, VU-mètre
- **Seulement ce dont vous avez besoin** : les parties du programme que vous n'utilisez pas se masquent dans les réglages
- **Pilotage MIDI**, raccourcis clavier, sortie auxiliaire pour un encodeur de diffusion
- Importe les palettes de Jingle Palette telles quelles ; interface en français, anglais, italien, espagnol, allemand, grec, hongrois et portugais du Brésil

Un thème clair est aussi disponible :

![Open Jingle Palette, thème clair](docs/images/screenshot-light.fr.png)

Découvrez son utilisation dans le [manuel illustré](docs/manual/README.fr.md), la
[liste complète des fonctions et des raccourcis clavier](docs/FEATURES.fr.md) et la suite
dans la [feuille de route](docs/ROADMAP.fr.md).

## Installation

Téléchargez la dernière version sur la
**[page des versions](https://github.com/flomine/open-jingle-palette/releases)** (voir aussi la
[page de téléchargement](docs/DOWNLOAD.fr.md)).

### Windows

- **Installeur** : `OpenJinglePalette-<version>-setup.exe`. Lancez-le et suivez les
  étapes ; Open Jingle Palette apparaît ensuite dans le menu Démarrer.
- **Version portable** : `OpenJinglePalette-<version>-windows-x64.zip`. Décompressez-le
  où vous voulez (même sur une clé USB) et lancez `openjp.exe`.

L'installeur n'est pas encore signé, Windows SmartScreen peut donc afficher un
avertissement : cliquez sur *Informations complémentaires*, puis *Exécuter quand même*.

### macOS (bêta)

macOS est la seule plateforme qui reste en bêta : elle est compilée automatiquement mais
a été peu testée sur de vrais Mac : **des testeurs sont recherchés**. Dites-nous sur le
[suivi des tickets](https://github.com/flomine/open-jingle-palette/issues) si elle démarre, joue
du son et répond à un contrôleur MIDI. Téléchargez
`OpenJinglePalette-<version>-macos-arm64-beta.dmg` (Apple silicon, macOS 14 ou plus
récent), ouvrez-le et faites glisser *Open Jingle Palette* dans *Applications*.
L'application n'est pas signée par Apple : la première fois, faites un clic droit dessus,
choisissez *Ouvrir*, puis confirmez. Les retours sur les problèmes sont bienvenus.

### Linux

Téléchargez `OpenJinglePalette-<version>-x86_64.AppImage`, rendez-le exécutable et
lancez-le :

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

L'AppImage fonctionne sur les distributions récentes (2024 et après). Des paquets pour
Arch Linux (AUR) et Flathub sont prévus.

Ou téléchargez le **Flatpak**, `OpenJinglePalette-<version>-x86_64.flatpak`, et installez-le
d'un double-clic dans votre logithèque, ou avec :

```sh
flatpak install OpenJinglePalette-*.flatpak
flatpak run io.github.flomine.open-jingle-palette
```

Il faut Flatpak et le dépôt Flathub (la plupart des distributions les ont ; le Flatpak
récupère tout seul le runtime KDE dont il a besoin). L'application tourne dans un bac à
sable qui peut atteindre votre dossier personnel, `/media` et `/run/media`. Il n'y a pas de
mise à jour automatique : téléchargez le nouveau fichier à chaque version.

Pour compiler le programme vous-même, voir [Compiler depuis les sources](docs/BUILDING.fr.md).

## Importer depuis Jingle Palette

Cliquez sur **Importer…** dans l'onglet *Palettes* et choisissez le fichier `palette.ini`
du dossier de Jingle Palette. Toutes les palettes sont ajoutées avec leurs boutons,
leurs volumes et leurs boucles. Les chemins relatifs partent du dossier du fichier INI ;
les chemins Windows absolus qui n'existent pas sur cet ordinateur sont recherchés à côté
du fichier INI. Copier tout le dossier de Jingle Palette (avec ses sons) suffit donc
en général.

## Emplacement des données

| Quoi          | Linux                                                    | Windows                                         |
|---------------|----------------------------------------------------------|-------------------------------------------------|
| Palettes      | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Réglages      | `~/.config/OpenJinglePalette/OpenJinglePalette.conf`     | Registre, `HKCU\Software\OpenJinglePalette`     |

Le fichier des palettes est en JSON lisible et il est réécrit de façon sûre après chaque
modification.

## Bugs et idées

Vous avez trouvé un bug, ou il vous manque une fonction pour votre studio ou votre
spectacle ? Ouvrez un [ticket (issue)](https://github.com/flomine/open-jingle-palette/issues),
en français ou en anglais :

- [Signaler un bug](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml) :
  indiquez ce que vous avez fait, ce qui s'est passé et ce que vous attendiez, avec votre
  version d'Open Jingle Palette et de votre système
- [Proposer une fonction](https://github.com/flomine/open-jingle-palette/issues/new?template=feature_request.yml) :
  décrivez comment vous l'utiliseriez (à l'antenne, pendant un spectacle…)

Avant d'ouvrir un nouveau ticket, vérifiez qu'il n'existe pas déjà ou que la fonction
n'est pas déjà prévue dans la [feuille de route](docs/ROADMAP.fr.md).

Pour une question, pour montrer comment vous utilisez le programme, ou pour parler d'une idée
avant d'en faire une demande de fonction, utilisez les [Discussions](https://github.com/flomine/open-jingle-palette/discussions).

## Contribuer

Les contributions sont les bienvenues : code, traductions, documentation et tests sur
votre propre matériel. Voir [Compiler depuis les sources](docs/BUILDING.fr.md) pour
commencer.

## Licence

Open Jingle Palette est un logiciel libre : vous pouvez le redistribuer et/ou le modifier
selon les termes de la licence publique générale GNU publiée par la Free Software
Foundation, soit la version 3 de la licence, soit (à votre choix) toute version
ultérieure. Voir [LICENSE](LICENSE).

miniaudio est sous double licence : domaine public (Unlicense) et MIT-0.
FFmpeg et SoundTouch sont utilisés comme bibliothèques sous licence GNU LGPL ; RtMidi est
sous une licence de type MIT.
