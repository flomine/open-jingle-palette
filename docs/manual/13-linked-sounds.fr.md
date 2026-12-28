<!-- Traduction de 13-linked-sounds.md : garder les deux fichiers à jour dans le même commit. -->

# 13. Les sons liés

[English](13-linked-sounds.md) | Français | [Español](13-linked-sounds.es.md) | [Português (Brasil)](13-linked-sounds.pt.md) · [Sommaire](README.fr.md) · Précédent : [Les projets](12-projects.fr.md) · Suivant : [La conduite](14-cue-list.fr.md)

> L'onglet **Groupes** et le menu *Groupe* des boutons peuvent être masqués : s'ils manquent, recochez *Sons liés* dans **Réglages → Fonctions** (voir le [chapitre 8](08-settings.fr.md)). Les groupes déjà dans le projet continuent de fonctionner.

Certains effets sont faits de plusieurs sons : le tonnerre, la pluie deux secondes plus
tard, une porte qui claque à cinq. Un **groupe** relie les boutons d'une telle scène pour
qu'un seul appui les démarre tous, chacun au bon moment.

## Créer un groupe

1. Clic droit sur un bouton puis **Groupe › Nouveau groupe…** ; donnez un nom au groupe.
2. Clic droit sur les autres boutons de la scène, puis **Groupe** et le nom du groupe. Des
   boutons d'autres palettes et des jingles permanents peuvent rejoindre le même groupe.

Chaque bouton d'un groupe affiche le nom du groupe en bas à gauche. L'onglet **Groupes** du
panneau latéral liste les groupes avec leur nombre de boutons, et propose *Démarrer*,
*Arrêter*, *Nouveau*, *Renommer* et *Supprimer* (supprimer un groupe garde ses boutons et
leurs sons).

**Sorties…** dans le même onglet envoie tous les sons du groupe vers les
[sorties](03-playing.fr.md#plusieurs-sorties) choisies quand le groupe est lancé, quoi que disent
les boutons.

## Ce que fait chaque bouton

**Groupe › Rôle dans le groupe…** règle ce que fait un bouton quand le groupe démarre :

- **Jouer** : le son démarre après son **délai** (0 : tout de suite). On peut monter ou
  baisser son volume pour ce groupe (*volume ajouté au sien*) sans toucher au bouton.
- **Arrêter** : le son est arrêté, par exemple une ambiance calme.
- **Baisser/monter à un niveau** : le son descend (ou monte) à un niveau, relatif à son
  propre volume, pendant une **durée de fondu** : une ambiance à −12 dB sous le tonnerre.
- **Fondu de sortie puis arrêt** : le son disparaît en fondu, puis s'arrête.
- **Relancer** : le son repart depuis son début.
- **Terminer la partie répétée** : un son qui [répète une partie](04-adjusting-a-sound.fr.md#léditeur-de-forme-donde)
  la joue jusqu'au bout, puis continue.

Chaque bouton garde ses propres effets, son point de départ et ses fondus. Les sons lancés
par un groupe mais dont le bouton est réglé sur *Ne pas interrompre* ne sont pas arrêtés par
le groupe.

## Démarrer et arrêter

Appuyer sur un bouton dont le rôle est **Jouer** démarre tout le groupe. Appuyer de nouveau
pendant que le groupe tourne l'arrête : les sons qui jouent s'arrêtent, et ceux qui
attendent encore leur délai sont annulés. Le bouton *Tout arrêter* arrête aussi les groupes.
Un bouton qui fait autre chose que jouer (arrêter, baisser, relancer) ne déclenche pas le
groupe : un appui dessus se comporte comme sur n'importe quel bouton. En mode *Lecture
tant que maintenu*, un bouton fonctionne seul.

Avec le *Mixage auto*, démarrer un groupe fait disparaître en fondu les sons qui n'en font
pas partie.

Copier un bouton, dupliquer une palette ou importer des palettes ne copie pas
l'appartenance aux groupes : une copie est un nouveau bouton, pas un membre de plus.

## Atténuation automatique : une voix sur un fond musical

L'atténuation (*ducking*) baisse les autres sons pendant qu'un son joue, puis les laisse
revenir. Elle n'a pas besoin de groupe : clic droit sur le bouton de la **voix**, puis
**Atténuation automatique…**.

- **Baisser de** : de combien les autres sons descendent, en dB (−12 dB par défaut).
- **Descente** et **Retour** : le temps que mettent les autres sons à descendre quand la
  voix démarre et à revenir quand elle se termine.
- **Baisse** : tous les autres sons (le flux compris), seulement ceux de la même
  palette, ou seulement les membres d'un groupe que vous choisissez. Le groupe permet de
  dire exactement quels sons sont des fonds musicaux. Supprimer le groupe retire ce choix.

Mettez la voix en pause ou en fondu de sortie et les autres reviennent. Un son lancé
pendant que la voix joue démarre déjà baissé. Les sons qui atténuent ne sont jamais baissés
eux-mêmes : deux voix ne se baissent donc pas l'une l'autre. L'atténuation est gardée avec
le bouton, dans sa palette ou son projet, et un petit badge indique les boutons qui atténuent.
