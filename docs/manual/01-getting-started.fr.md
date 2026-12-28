<!-- Traduction de 01-getting-started.md : garder les deux fichiers à jour dans le même commit. -->

# 1. Premiers pas

[English](01-getting-started.md) | Français | [Español](01-getting-started.es.md) | [Português (Brasil)](01-getting-started.pt.md) · [Sommaire](README.fr.md) · Suivant : [Remplir une palette](02-filling-a-palette.fr.md)

## Installer et lancer

Téléchargez la dernière version sur la
[page des versions](https://github.com/flomine/open-jingle-palette/releases) :

- **Windows** : lancez l'installeur (`…-setup.exe`), puis démarrez *Open Jingle Palette*
  depuis le menu Démarrer. Le zip portable fonctionne aussi : décompressez-le et lancez
  `openjp.exe`.
- **macOS** (bêta) : ouvrez le `.dmg` et faites glisser l'application dans *Applications* ;
  la première fois, faites un clic droit dessus et choisissez *Ouvrir* (voir la
  [page de téléchargement](../DOWNLOAD.fr.md)). Des testeurs sont recherchés.
- **Linux** : rendez l'AppImage exécutable (`chmod +x OpenJinglePalette-*.AppImage`) et
  lancez-la.

Au premier démarrage, le programme demande s'il faut tout afficher ou vous laisser choisir
les parties dont vous vous servez (voir **Fonctions** au [chapitre 8](08-settings.fr.md)),
puis la fenêtre affiche une palette vide appelée *Ma palette*.

## La fenêtre

![La fenêtre principale](images/fr/overview.png)

1. **Afficheur** : le compte à rebours du son à l'antenne en grands chiffres à sept
   segments, son nom et celui de la palette, une barre d'avancement, les barres de spectre,
   l'heure, la date et le numéro de semaine (voir le [chapitre 3](03-playing.fr.md)). Le
   compte à rebours passe au rouge quelques secondes avant la fin.
2. **VU-mètre** : le niveau des canaux gauche et droit.
3. **Jingles permanents** : des boutons qui restent à l'écran quelle que soit la palette
   (voir le [chapitre 5](05-palettes-and-hot-jingles.fr.md)).
4. **Boutons de la palette** : un son chacun, 5 rangées de 6 par défaut (la grille se règle,
   voir le [chapitre 5](05-palettes-and-hot-jingles.fr.md)). Le numéro est en haut à gauche,
   la durée ou le temps restant en bas à droite.
5. **Panneau latéral** : la liste des palettes, le top horaire et le flux réseau.
6. **Modes** : *Mixage auto*, *Relance auto*, *Lecture maintenue*, *Affecter* et *Pré-écoute*
   (voir le [chapitre 3](03-playing.fr.md)).
7. **Volume** : le volume général de la sortie principale.
8. **Tout arrêter** : arrête tous les sons d'un coup (touche **Échap**). À côté : *MIDI*,
   *Réglages* et *À propos*.

## Lire un bouton

![Les boutons dans différents états](images/fr/buttons.png)

- **Gris** : un son est affecté et prêt.
- **Vert** : en lecture. La partie déjà jouée est plus sombre et le temps restant
  s'affiche dans le coin. Un vert plus clair signale un son en train de baisser en fondu.
- **Coloré** : une couleur choisie pour le bouton. Pendant la lecture, une bande de sa
  couleur reste visible à gauche.
- **Rouge avec « fichier introuvable »** : le fichier son a été déplacé ou supprimé.
- **Sombre** : bouton vide, un peu plus foncé que les autres.
- **Contour rouge** : le son se termine dans quelques secondes.

Ces descriptions correspondent au thème sombre. Dans le thème clair, les gris deviennent
clairs et les boutons vides sont les plus pâles (voir [Réglages](08-settings.fr.md)).

De petits badges en haut à droite indiquent les réglages du bouton :

| Badge | Signification |
|-------|---------------|
| ⟳ | En boucle |
| dB | Volume propre au bouton |
| FX | Effets (égaliseur, réverbération, vitesse) |
| DÉB | Point de départ |
| STOP / REL / MAINT | Mode de lecture propre : nouvel appui pour arrêter, pour relancer, ou lecture tant que maintenu |
| PROT. | Protégé : ni un nouvel appui ni le mixage auto ne l'arrêtent |
| ATTÉN. | Atténuation : baisse les autres sons pendant qu'il joue (voir le [chapitre 13](13-linked-sounds.fr.md)) |
| LU | Niveau normalisé (voir le [chapitre 4](04-adjusting-a-sound.fr.md)) |

Si vous préférez les images aux lettres, cochez **Afficher les indicateurs des boutons sous
forme d'icônes** dans les [réglages](08-settings.fr.md). Chaque badge devient alors une
petite icône sur un disque sombre, lisible sur toutes les couleurs de bouton : une flèche
circulaire (boucle), un haut-parleur (volume propre), une étincelle (effets), un drapeau
(point de départ), un carré (STOP), une barre avec une flèche qui revient vers elle (REL),
une flèche sur une barre (MAINT), un cadenas (PROT.) et trois barres égales (normalisé) et une flèche vers le bas sur une ligne (ATTÉN.).

## Enregistrer

Il n'y a rien à enregistrer : chaque modification est écrite sur le disque aussitôt.
Pour garder une copie de toutes vos palettes, utilisez **Exporter…** dans l'onglet
*Palettes* (voir le [chapitre 5](05-palettes-and-hot-jingles.fr.md)).

Si vous fermez la fenêtre pendant qu'un son joue, le programme demande confirmation.
