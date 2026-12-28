<!-- Traduction de 15-show-safety.md : garder les deux fichiers à jour dans le même commit. -->

# 15. La sécurité du spectacle

[English](15-show-safety.md) | Français | [Español](15-show-safety.es.md) | [Português (Brasil)](15-show-safety.pt.md) · [Sommaire](README.fr.md) · Précédent : [La conduite](14-cue-list.fr.md)

Rien ne doit mal tourner pendant une représentation. Ce chapitre réunit ce que fait le
programme pour protéger un spectacle.

## Sauvegarde automatique, annuler et sauvegardes

Chaque modification est enregistrée aussitôt (dans le fichier du projet s'il y en a un). En
plus :

- **Annuler** et **Rétablir** (boutons de l'onglet *Palettes*, **Ctrl+Z** et **Ctrl+Maj+Z**)
  reculent et avancent dans les modifications de la séance : affectations, déplacements,
  volumes, groupes, conduite… Les modifications très rapprochées, comme faire glisser un
  curseur, ne font qu'une étape. Ouvrir ou fermer un projet repart d'un historique vide.
  Annuler est verrouillé en mode spectacle.
- **Sauvegardes** : environ toutes les cinq minutes, pendant que vous travaillez, une copie
  datée des palettes est conservée (les 40 dernières). **Sauvegardes…** ouvre leur dossier ;
  pour en récupérer une, utilisez **Importer…** dans l'onglet *Palettes* et choisissez le
  fichier.

## Les sons en mémoire

Avec **Charger les sons du projet en mémoire** (réglages, activé par défaut), le programme
décode en arrière-plan tous les sons du projet dès son ouverture, en commençant par la
palette affichée ; la barre d'état montre l'avancement. Joué depuis la mémoire, un son ne
touche ni le disque ni le décodeur : un disque lent ou en veille, un dossier réseau ou un
ordinateur occupé ne peuvent plus retarder un jingle. Cela prend environ 23 Mo par minute
de son ; la **limite de mémoire** (1 Go par défaut) l'arrête là, et les sons qui ne tiennent
pas sont simplement joués depuis le disque comme avant. Les flux ne peuvent pas être
chargés. Un son modifié sur le disque est relu.

## Vérification avant le spectacle

Dans l'onglet *Projet*, **Vérification avant spectacle…** ouvre chaque son du projet, en
lit le début, et signale ce qui ne va pas : un fichier absent ou abîmé, une position de
départ au-delà de la fin du son, un groupe ou une conduite qui pointe vers un bouton qui
n'existe plus, une sortie audio qui ne répond pas. Elle nomme aussi les sorties
utilisées par le projet qui ne sont pas réglées sur cet ordinateur ou dont la carte son n'est
pas connectée. Les flux ne peuvent pas être vérifiés
à l'avance. Lancez-la avant de passer à l'antenne.

Si un son ne peut quand même pas jouer pendant le spectacle (un groupe ou une conduite le
démarre), un message dans la barre d'état dit lequel, il est écrit dans le journal, et les
autres sons continuent.

## Si la carte son disparaît

Si une carte son USB est débranchée (ou que son câble se détache) pendant un spectacle, la
barre d'état le dit et le programme essaie toutes les quelques secondes de rouvrir la sortie.
Dès que la carte est de retour, la lecture reprend dessus **sans redémarrer le programme** ;
les sons qui jouaient sont conservés. Il en va de même quand la carte choisie est branchée
après le démarrage du programme sur une autre. Chaque événement est écrit dans le journal.

En attendant, le son n'est pas obligé de s'arrêter : choisissez un **Secours de la sortie
principale** dans l'onglet *Sorties* des [réglages](08-settings.fr.md#sorties) et il prend le
relais ; laissez **Secours principal** coché pour que les sons d'une autre sortie aillent à la
principale tant que sa carte est absente.

## Après un plantage

Pendant que le programme tourne, il garde un fichier témoin. Si le programme est tué,
si l'ordinateur perd le courant ou si le programme plante, le témoin est encore là au
démarrage suivant, et le programme :

- rouvre le projet qui était ouvert, sur la palette qui était affichée, avec le curseur de la
  conduite là où il était et le mode spectacle toujours actif s'il l'était ;
- garde une copie de vos fichiers tels que le plantage les a laissés (dossier de
  **Sauvegardes…**, fichiers nommés *after-crash-…*) ;
- vous dit ce qui s'est passé, avec les derniers événements du **journal**. Le journal est le
  fichier texte `openjp.log` du dossier de données du programme ; joignez-le à un rapport
  de bogue.

## Le mode spectacle

Le **mode spectacle** (bouton de la barre du bas) verrouille toute modification : assigner
des sons, effacer, déplacer et coller des boutons, modifier les palettes, les groupes et la
conduite, les réglages et les commandes de projet. Seule la lecture reste possible : les
boutons, les palettes, GO, *Tout en fondu*, *Tout arrêter*, le MIDI. Les curseurs de volume
des boutons restent verrouillés.

- Cliquez sur le bouton pour entrer en mode spectacle. Il devient rouge.
- Pour en sortir, **maintenez le bouton deux secondes** ou, si vous avez défini un **code de
  déverrouillage** dans les réglages, cliquez dessus et saisissez le code.
- Le mode spectacle est mémorisé : si le programme redémarre en plein spectacle, il revient
  verrouillé.
