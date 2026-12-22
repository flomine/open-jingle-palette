<!-- Traduction de 09-coming-from-jingle-palette.md : garder les deux fichiers à jour dans le même commit. -->

# 9. Venir de Jingle Palette

[English](09-coming-from-jingle-palette.md) | Français | [Español](09-coming-from-jingle-palette.es.md) | [Português (Brasil)](09-coming-from-jingle-palette.pt.md) · [Sommaire](README.fr.md) · Précédent : [Réglages](08-settings.fr.md) · Suivant : [Au théâtre](10-theatre.fr.md)

Open Jingle Palette lit les palettes de Jingle Palette 4.x pour Windows.

## Importer ses palettes

1. Copiez tout le dossier de Jingle Palette, avec ses sons, sur l'ordinateur (sous
   Windows, il peut rester où il est).
2. Dans l'onglet **Palettes**, cliquez sur **Importer…** et choisissez le fichier
   `palette.ini` de ce dossier.
3. Toutes les palettes sont ajoutées après les vôtres, avec leurs boutons, leurs volumes
   et leurs boucles. Un message indique combien ont été importées et combien de sons
   sont introuvables.

Les chemins sont convertis automatiquement :

- les chemins relatifs partent du dossier de `palette.ini` ;
- les chemins Windows qui n'existent pas sur cet ordinateur (autre lettre de lecteur,
  autre dossier) sont recherchés à côté de `palette.ini` ;
- sous Linux, majuscules et minuscules n'ont pas besoin de correspondre.

Les sons encore introuvables apparaissent en rouge avec *fichier introuvable* :
réaffectez-les avec **Affecter** (voir le [chapitre 2](02-filling-a-palette.fr.md)).

## Ce qui change

| Jingle Palette | Open Jingle Palette |
|----------------|---------------------|
| Volume de 0 à 100 | Volume en décibels (100 devient 0 dB, 50 devient −6 dB) |
| Enregistrer la palette | Inutile : chaque modification est enregistrée aussitôt |
| Touches R, H, M, A, N, C, E, L, Échap | Les mêmes touches |
| Un fichier pour le top horaire | Bips intégrés ou n'importe quel son, jingle facultatif, toutes les heures |

Et tout ce qui est nouveau : jingles permanents, effets, modes de lecture par bouton,
couleurs et libellés, MIDI, sortie auxiliaire, Linux… Voir la
[liste des fonctions](../FEATURES.fr.md).
