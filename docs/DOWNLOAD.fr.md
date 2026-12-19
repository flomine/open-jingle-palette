# Téléchargement

[English](DOWNLOAD.md) | Français

Open Jingle Palette est un logiciel libre (GNU GPL). Téléchargez la dernière version sur la
**[page des versions](https://github.com/flomine/open-jingle-palette/releases/latest)**.

## Windows

- **Installeur** : `OpenJinglePalette-<version>-setup.exe`. Lancez-le et suivez les
  étapes ; Open Jingle Palette apparaît ensuite dans le menu Démarrer.
- **Version portable** : `OpenJinglePalette-<version>-windows-x64.zip`. Décompressez-le où
  vous voulez (même sur une clé USB) et lancez `openjp.exe`.

### Signature du code

La signature gratuite de la version Windows est en cours de mise en place avec la
[SignPath Foundation](https://signpath.org), qui fournit des certificats aux projets libres,
grâce à [SignPath.io](https://signpath.io). La demande auprès de la SignPath Foundation est
en cours. Tant que les fichiers Windows ne sont pas signés, SmartScreen peut afficher un
avertissement : cliquez sur *Informations complémentaires*, puis *Exécuter quand même*.

Les fichiers Windows sont compilés à partir du code source public par
[GitHub Actions](https://github.com/flomine/open-jingle-palette/actions), la compilation peut
donc être vérifiée.

## Linux

Téléchargez `OpenJinglePalette-<version>-x86_64.AppImage`, rendez-le exécutable et lancez-le :

```sh
chmod +x OpenJinglePalette-*.AppImage
./OpenJinglePalette-*.AppImage
```

L'AppImage fonctionne sur les distributions récentes (2024 et après). Des paquets pour
Arch Linux (AUR) et Flathub sont prévus.

## Depuis le code source

Voir [Compiler depuis les sources](BUILDING.fr.md).
