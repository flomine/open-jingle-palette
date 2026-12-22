# Téléchargement

[English](DOWNLOAD.md) | Français | [Español](DOWNLOAD.es.md) | [Português (Brasil)](DOWNLOAD.pt.md)

Open Jingle Palette est un logiciel libre (GNU GPL). Téléchargez la dernière version sur la
**[page des versions](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Installeur** : `OpenJinglePalette-<version>-setup.exe`. Lancez-le et suivez les
  étapes ; Open Jingle Palette apparaît ensuite dans le menu Démarrer.
- **Version portable** : `OpenJinglePalette-<version>-windows-x64.zip`. Décompressez-le où
  vous voulez (même sur une clé USB) et lancez `openjp.exe`.

### Avertissement de Windows

Les fichiers Windows ne sont pas encore signés : Windows SmartScreen peut donc afficher un
avertissement la première fois. Cliquez sur *Informations complémentaires*, puis *Exécuter
quand même*. C'est courant pour un jeune programme libre encore peu téléchargé.

Les fichiers sont compilés à partir du code source public par
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), la compilation peut
donc être vérifiée.

## macOS (bêta)

macOS est la seule plateforme qui reste en bêta : elle est compilée automatiquement mais a
été peu testée sur de vrais Mac. **Des testeurs sont recherchés** : dites-nous sur le
[suivi des tickets](https://github.com/flomine/open-jingle-palette/issues) si elle démarre,
joue du son et répond à un contrôleur MIDI, en joignant le journal (voir la section
*Signaler un problème* du mode d'emploi).

Téléchargez `OpenJinglePalette-<version>-macos-arm64-beta.dmg` (Apple silicon, macOS 14 ou
plus récent), ouvrez-le et faites glisser *Open Jingle Palette* dans *Applications*.

### Avertissement de macOS

L'application n'est pas signée par Apple : la première fois, macOS refuse de l'ouvrir d'un
double-clic. Faites un clic droit (ou Contrôle-clic) sur l'application, choisissez
*Ouvrir*, puis confirmez. Si macOS dit que l'application est endommagée, tapez
`xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"` dans le Terminal.
Les Mac à processeur Intel ne sont pas encore couverts : compilez depuis le code source
(voir [Compiler depuis les sources](BUILDING.fr.md)).

## Linux

Téléchargez `OpenJinglePalette-<version>-x86_64.AppImage`, rendez-le exécutable et lancez-le :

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

## Depuis le code source

Voir [Compiler depuis les sources](BUILDING.fr.md).
