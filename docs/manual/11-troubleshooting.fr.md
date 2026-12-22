<!-- Traduction de 11-troubleshooting.md : garder les deux fichiers à jour dans le même commit. -->

# 11. Dépannage

[English](11-troubleshooting.md) | Français | [Español](11-troubleshooting.es.md) | [Português (Brasil)](11-troubleshooting.pt.md) · [Sommaire](README.fr.md) · Précédent : [Au théâtre](10-theatre.fr.md) · Suivant : [Les projets](12-projects.fr.md)

## Pas de son

- Regardez le message en bas de la fenêtre. *Aucun périphérique audio n'a pu être
  ouvert ; fonctionnement sans son* signifie qu'aucune sortie ne fonctionne : vérifiez
  que la carte son est branchée et qu'un autre programme ne l'utilise pas en exclusivité,
  puis choisissez-la à nouveau dans **Réglages → Sortie audio**.
- Vérifiez le curseur **Volume** principal, le volume du bouton (**Volume et effets…**)
  et le volume du système.
- Pour une carte son USB branchée après le démarrage du programme, choisissez-la dans les
  réglages.

## Un bouton est rouge

- **fichier introuvable** : le fichier a été déplacé, renommé ou supprimé. Faites un clic
  droit sur le bouton et choisissez **Affecter un fichier…** pour le retrouver. Le chemin
  complet attendu s'affiche en bas du menu du bouton.
- **lecture impossible** : le fichier existe mais ne peut pas être décodé. Survolez le
  bouton pour voir la raison, et essayez de convertir le fichier en WAV ou en MP3.

## Le flux ne joue pas

- Vérifiez l'adresse dans un navigateur ou un autre lecteur.
- *Échec de la connexion* est suivi de la raison donnée par le serveur. Certaines
  stations demandent l'adresse exacte du flux (finissant souvent par `.mp3`, `.aac` ou
  `/live`), pas celle de leur site web.

## Le MIDI ne fait rien

- Branchez le contrôleur avant d'ouvrir la fenêtre MIDI, puis choisissez-le dans
  **Entrée MIDI**.
- Appuyez sur un pad pendant que la fenêtre MIDI est ouverte : si rien n'est *Reçu*, le
  système ne voit pas le contrôleur. Sous Windows, fermez les autres programmes qui
  pourraient l'utiliser.
- Tant que la fenêtre MIDI est ouverte, le contrôleur ne joue rien : fermez-la.

## Windows met en garde contre l'installeur

L'installeur n'est pas encore signé : Windows SmartScreen affiche *Windows a protégé
votre ordinateur*. Cliquez sur **Informations complémentaires**, puis sur **Exécuter
quand même**.

## macOS n'ouvre pas l'application

La version macOS est en bêta et n'est pas signée par Apple. Faites un clic droit sur
l'application, choisissez **Ouvrir**, puis confirmez. Si macOS dit que l'application est
endommagée, tapez `xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"`
dans le Terminal.

## L'AppImage ne démarre pas (Linux)

- Rendez-la exécutable : `chmod +x OpenJinglePalette-*.AppImage`.
- Si une erreur parle de FUSE, installez-le (`libfuse2` sur la plupart des distributions,
  `libfuse2t64` sur Ubuntu 24.04) ou lancez l'AppImage avec `--appimage-extract-and-run`.

## La langue n'a pas changé

La langue choisie dans les réglages s'applique au prochain démarrage.

## Repartir de zéro

Les palettes et les réglages sont gardés ici :

| Quoi | Linux | Windows |
|------|-------|---------|
| Palettes | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Réglages | `~/.config/OpenJinglePalette/OpenJinglePalette.conf` | Registre, `HKCU\Software\OpenJinglePalette` |

Fermez le programme et renommez ces fichiers (ne les supprimez pas, ils peuvent servir
pour signaler un problème) : il redémarre comme au premier jour.

## Signaler un problème

Le programme tient un **fichier journal** qui aide à trouver la cause d'un problème. Il
note la version, le système, les périphériques audio et MIDI, et les événements utiles :
sons introuvables ou illisibles, projets ouverts et enregistrés, mesures en échec, flux qui
s'arrête, et les messages d'erreur de Qt et de FFmpeg. Rien n'est jamais envoyé nulle part :
c'est vous qui décidez de le partager. Votre dossier personnel y est écrit `~`.

- Le journal est `openjp.log`, dans le dossier `logs` à côté des palettes (voir le tableau
  ci-dessus). Les trois exécutions précédentes sont gardées sous `openjp.1.log`,
  `openjp.2.log` et `openjp.3.log`.
- Dans **À propos**, **Ouvrir le dossier du journal** le montre, et **Copier les
  informations de diagnostic** copie la version, le système et les dernières lignes du
  journal, prêtes à coller dans un rapport.
- Un journal qui ne se termine pas par *Closed normally* appartient à une exécution
  interrompue (plantage, ou ordinateur éteint).
- Pour trouver un problème qui survient pendant un spectacle, cochez d'avance **Journal
  détaillé (chaque appui de bouton)** dans les [réglages](08-settings.fr.md) : chaque bouton
  appuyé est alors noté aussi. Décochez-le ensuite, le fichier grossit plus vite.

## Toujours bloqué ?

Ouvrez un [ticket](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml),
en français ou en anglais, avec votre version (indiquée dans **À propos**) et votre
système, et collez les informations de diagnostic copiées depuis **À propos**.
