<!-- Traduction de 02-filling-a-palette.md : garder les deux fichiers à jour dans le même commit. -->

# 2. Remplir une palette

[English](02-filling-a-palette.md) | Français | [Español](02-filling-a-palette.es.md) | [Português (Brasil)](02-filling-a-palette.pt.md) · [Sommaire](README.fr.md) · Précédent : [Premiers pas](01-getting-started.fr.md) · Suivant : [Jouer](03-playing.fr.md)

## Affecter des sons

Il y a trois façons de mettre un son sur un bouton :

- **Glisser-déposer** un ou plusieurs fichiers audio depuis le gestionnaire de fichiers
  sur un bouton. Plusieurs fichiers remplissent les boutons libres suivants, dans l'ordre.
- **Mode affectation** : cliquez sur **Affecter** (touche **A**). Tous les boutons
  prennent un contour violet ; cliquez sur l'un d'eux et choisissez son fichier.

  ![Le mode affectation](images/fr/assign-mode.png)

- **Menu du bouton** : clic droit sur un bouton, puis **Affecter un fichier…**.

Presque tous les formats audio fonctionnent : MP3, WAV, FLAC, OGG, Opus, M4A/AAC, WMA,
AIFF, MP2… Un bouton en lecture ne peut pas être modifié : arrêtez-le d'abord.

## Le menu du bouton

Faites un clic droit sur un bouton (ou appuyez sur la touche **Menu** quand il a le
focus) pour ouvrir son menu :

![Le menu d'un bouton](images/fr/button-menu.png)

- **Lire** / **Arrêter** et **Pause** / **Reprendre**
- **Affecter un fichier…**
- **Libellé…** : texte affiché sur le bouton à la place du nom du fichier
- **Couleur** : dix couleurs prêtes, **Autre…** pour n'importe quelle couleur, ou
  **Aucune couleur**
- **Volume et effets…** et **Point de départ…** (voir le [chapitre 4](04-adjusting-a-sound.fr.md))
- **En boucle** et **Mode de lecture** (voir le [chapitre 4](04-adjusting-a-sound.fr.md))
- **Jouer après le signal horaire** (voir le [chapitre 6](06-time-announce-and-streams.fr.md))
- **Vider** : retire le son du bouton
- **Copier**, **Coller** et **Coller les réglages seuls** (voir plus bas)
- **Rangée** et **Colonne** : insérer ou supprimer une rangée ou une colonne (voir le
  [chapitre 5](05-palettes-and-hot-jingles.fr.md))
- En bas, en gris : le chemin complet du fichier

## Copier et coller

**Copier** (**Ctrl+C** avec le pointeur sur le bouton) mémorise un bouton avec tous ses
réglages : son, libellé, couleur, volume, effets, points de départ et de fin, boucle et
mode de lecture. **Coller** (**Ctrl+V**) le place sur un autre bouton, dans la même
palette, dans une autre palette ou parmi les jingles permanents. Si la cible a déjà un
son, le programme demande confirmation avant de le remplacer.

**Coller les réglages seuls** (**Ctrl+Maj+V**) applique uniquement le volume, les effets
et la couleur à un bouton qui a déjà un son, lequel garde son son, son libellé et son mode
de lecture. C'est un moyen rapide de donner le même volume et les mêmes effets à
plusieurs boutons.

Un bouton qui joue ne peut pas être modifié : rien n'est collé dessus.

## Déplacer et copier par glisser-déposer

Un simple appui joue le bouton tout de suite : pour en glisser un, maintenez **Maj** (pour
le déplacer) ou **Ctrl** (pour le copier) pendant que vous appuyez et glissez, puis
déposez-le sur un autre bouton, dans la palette ou parmi les jingles permanents.

- **Maj + glisser** déplace le bouton. Si la cible a un son, les deux boutons échangent
  leur place : rien n'est perdu.
- **Ctrl + glisser** copie le bouton avec tous ses réglages. Si la cible a un son, le
  programme demande confirmation avant de le remplacer.

Un bouton qui joue ne peut être ni déplacé ni remplacé.

## Libellés et couleurs

Par défaut, un bouton affiche le nom de son fichier, les tirets bas remplacés par des
espaces (`Porte_qui_claque.wav` devient *Porte qui claque*). **Libellé…** permet d'écrire
autre chose, par exemple un numéro d'effet ou un nom plus court. Laissez-le vide pour
revenir au nom du fichier.

Les couleurs aident à trouver un son d'un coup d'œil : par exemple une couleur par type
de son (ambiances, bruitages, musiques) ou par personnage. Le texte passe
automatiquement en foncé sur les couleurs claires.

La police, la taille des libellés et ce qui s'affiche dans les coins se règlent dans les
réglages (voir le [chapitre 8](08-settings.fr.md)).
