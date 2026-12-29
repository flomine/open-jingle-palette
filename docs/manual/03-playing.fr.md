<!-- Traduction de 03-playing.md : garder les deux fichiers à jour dans le même commit. -->

# 3. Jouer

[English](03-playing.md) | Français | [Español](03-playing.es.md) | [Português (Brasil)](03-playing.pt.md) · [Sommaire](README.fr.md) · Précédent : [Remplir une palette](02-filling-a-palette.fr.md) · Suivant : [Régler un son](04-adjusting-a-sound.fr.md)

## Lancer et arrêter

- **Cliquez** sur un bouton pour jouer son son. Il part immédiatement : le début de
  chaque son est gardé prêt en mémoire.
- **Cliquez à nouveau** pour l'arrêter (sauf si les modes ci-dessous en décident autrement).
- Plusieurs boutons peuvent jouer en même temps.
- **Tout arrêter** (touche **Échap**) arrête tous les sons d'un coup. Il n'arrête pas le
  flux réseau.

Au clavier, passez d'un bouton à l'autre avec **Tab** et appuyez sur **Espace** ou
**Entrée**.

## Pause

Faites un clic droit sur un bouton en lecture et choisissez **Pause**. Le bouton
clignote ; cliquez dessus (ou choisissez **Reprendre**) pour continuer là où il s'était
arrêté.

## L'afficheur

![L'afficheur](images/fr/display.png)

Le grand compte à rebours indique le temps restant du dernier son lancé. Quand ce son
se termine, il affiche le précédent encore en lecture. Un son en boucle affiche
*BOUCLE* au lieu d'une durée.

Sous le compte à rebours, une fine barre montre l'avancement du son, avec le temps écoulé
et la durée totale (*0:03 / 0:07*) et, quand plusieurs sons sont à l'antenne, leur nombre.
Si le projet a une conduite, la gauche de l'afficheur indique le repère que le prochain
**GO** va lancer. Entre le texte et le compte à
rebours, des barres montrent le spectre du son, des graves à gauche aux aigus à droite, en
vert, jaune et rouge, avec un repère qui retombe lentement derrière chaque crête (on peut les
désactiver dans les réglages). Le compte à rebours et l'heure sont dessinés comme sur un afficheur à sept
segments ; un format d'heure avec des lettres (comme AM/PM) utilise la police ordinaire.

Quelques secondes avant la fin (3 par défaut, voir le [chapitre 8](08-settings.fr.md)),
l'afficheur clignote en rouge et le bouton prend un contour rouge : c'est le moment de
préparer le son suivant.

## Les modes

Les cinq boutons en bas à gauche changent la façon dont les boutons réagissent. Leur
raccourci clavier est indiqué dans leur info-bulle.

- **Mixage auto** (touche **M**) : lancer un son baisse en fondu ceux qui jouent déjà.
  Le fondu dure 1,5 seconde par défaut (voir le [chapitre 8](08-settings.fr.md)). Utile
  à l'antenne pour enchaîner les jingles ; souvent désactivé au théâtre, où une ambiance
  et un bruitage jouent ensemble.
- **Relance auto** (touche **R**) : cliquer sur un bouton en lecture le relance depuis
  le début au lieu de l'arrêter.
- **Lecture maintenue** (touche **H**) : le son ne joue que tant que le bouton est
  maintenu, comme un bouton de sonnette. Relance auto et lecture maintenue s'excluent.
- **Affecter** (touche **A**) : le prochain clic choisit le fichier d'un bouton
  (voir le [chapitre 2](02-filling-a-palette.fr.md)).
- **Pré-écoute** (touche **P**) : les boutons jouent au casque seulement, et rien n'est envoyé
  à l'antenne ni en salle. Les sons déjà à l'antenne continuent. Un nouveau clic sur le bouton
  l'arrête, et **P** encore une fois revient à la normale. **Pré-écoute** dans le menu d'un
  bouton fait la même chose pour un seul son. Le casque se choisit dans l'onglet **Sorties**
  des réglages, à la dernière ligne.

Chaque bouton peut aussi avoir son propre mode, quels que soient ces boutons
(voir le [chapitre 4](04-adjusting-a-sound.fr.md)).

## Volume

Le curseur **Volume** règle le niveau de la sortie principale. Il ne change ni le volume
propre à chaque bouton, ni la sortie auxiliaire (voir le [chapitre 8](08-settings.fr.md)).

## La musique d'un autre programme

**Musique ⏯** met en pause le lecteur de musique de l'ordinateur (Spotify, VLC, un
navigateur…) et le relance, comme la touche multimédia d'un clavier : coupez la musique
d'attente, lancez vos jingles, puis relancez-la. Le bouton ne choisit pas de morceau et ne
règle pas le volume. Sous Linux, les lecteurs en cours sont mis en pause ; sous Windows, la
touche multimédia est envoyée au lecteur que Windows choisit. Le bouton n'existe pas sous
macOS et se masque dans l'onglet **Fonctions** des réglages. Un pad MIDI peut lui être
affecté.

Sous Ubuntu, un Firefox installé en « snap » refuse un programme lancé depuis le gestionnaire de fichiers. Le bouton fait alors passer sa demande par le gestionnaire de session du système (`systemd-run`), uniquement pour lire si le lecteur joue et pour le mettre en pause ou le relancer.

## Plusieurs sorties

![L'onglet Sorties du panneau latéral](images/fr/tab-outputs.png)

Un son peut aller vers un autre haut-parleur que les autres : un téléphone qui sonne sur scène,
la pluie dans les retours. Réglez les sorties dans les réglages
([chapitre 8](08-settings.fr.md)), puis choisissez **Sortie** dans le menu d'un bouton et cochez
une ou plusieurs d'entre elles. Une petite flèche avec le numéro de la sortie apparaît sur le
bouton. Un bouton laissé sur *Sortie principale* joue comme avant.

Un [groupe](13-linked-sounds.fr.md) et un [repère](14-cue-list.fr.md) peuvent aussi choisir les
sorties ; le choix du repère passe avant celui du groupe, qui passe avant celui du bouton.

L'onglet **Sorties** du panneau latéral montre un vumètre et un volume pour chaque sortie,
casque compris.
