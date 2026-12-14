<!-- Traduction de 15-show-safety.md : garder les deux fichiers à jour dans le même commit. -->

# 15. La sécurité du spectacle

[English](15-show-safety.md) | Français · [Sommaire](README.fr.md) · Précédent : [La conduite](14-cue-list.fr.md)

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
