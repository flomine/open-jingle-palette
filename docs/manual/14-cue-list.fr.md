<!-- Traduction de 14-cue-list.md : garder les deux fichiers à jour dans le même commit. -->

# 14. La conduite

[English](14-cue-list.md) | Français | [Español](14-cue-list.es.md) | [Português (Brasil)](14-cue-list.pt.md) · [Sommaire](README.fr.md) · Précédent : [Les sons liés](13-linked-sounds.fr.md) · Suivant : [La sécurité du spectacle](15-show-safety.fr.md)

> L'onglet **Conduite**, le bouton GO et ses touches peuvent être masqués : s'ils manquent, recochez *Conduite* dans **Réglages → Fonctions** (voir le [chapitre 8](08-settings.fr.md)). Les repères restent dans le projet.

Au théâtre, le son suit le texte. L'onglet **Conduite** du panneau latéral contient la
**conduite** du spectacle : des lignes numérotées comme *Q12 — le facteur entre*, jouées l'une
après l'autre avec un seul grand bouton **GO**. La conduite est enregistrée avec les
palettes, et avec le projet quand il y en a un.

![L'onglet Conduite](images/fr/tab-cues.png)

## Écrire la conduite

**Ajouter** crée un repère après celui qui est sélectionné, avec le numéro suivant. Pour
chaque repère :

- un **numéro** (texte libre : *12*, *Q12*, *3A*), un **titre**, la référence au **texte**
  (page ou ligne) et une **note** pour l'opérateur ;
- sa **réplique** : les mots, ou ce qui se passe sur scène, que le repère attend. Elle s'affiche
  en gros caractères dans la vue plein écran ;
- ce qu'il **lance** : soit **un groupe** (voir [Les sons liés](13-linked-sounds.fr.md)), soit
  **une liste d'actions sur des boutons**. Une action est *Jouer*, *Arrêter*, *Baisser/monter à
  un niveau*, *Fondu de sortie puis arrêt*, *Relancer* ou *Terminer la partie répétée*, avec son délai, son volume ou son
  niveau et sa durée de fondu. N'importe quel bouton convient, de n'importe quelle palette
  ou parmi les jingles permanents ; un repère retrouve son bouton quand on le déplace, mais
  pas quand on l'efface ou le remplace par une copie. *Baisser/monter à un niveau* avec une
  durée de 0 règle simplement le volume ;
- les **sorties** où vont ses sons, pour ce repère seulement ; sinon celles du groupe ou des
  boutons (voir [Plusieurs sorties](03-playing.fr.md#plusieurs-sorties)) ;
- **quand il part** : *seulement quand j'appuie sur GO*, *après le départ du repère
  précédent* ou *après la fin du repère précédent*, avec une attente. Un repère qui en suit
  un autre est marqué **↪** dans la liste.

**Modifier**, **Supprimer**, **Monter** et **Descendre** gèrent la liste.

## Jouer le spectacle

Le panneau montre le repère joué en dernier (*En cours*) et celui que GO va lancer
(*Suivant*), avec sa référence au texte et sa note.

- **GO**, ou la **barre d'espace** (la touche se change dans les réglages ; elle n'est prise
  que si le projet a des repères), lance le repère suivant et avance.
- **Annuler GO** (ou la touche **Retour arrière**, modifiable aussi) reprend le dernier GO :
  ce que ce repère a lancé s'arrête par un court fondu, ce qu'il devait encore lancer est
  annulé et le curseur revient sur lui, prêt à repartir. Cela ne ramène pas un son que le
  repère avait arrêté, et ne vaut que pour le dernier GO : déplacer le curseur le rend définitif.
- Un repère réglé pour suivre un autre part tout seul, et le panneau l'indique. Appuyer sur
  GO entre-temps le lance tout de suite.
- **Retour** et **Passer** déplacent le curseur sans rien jouer, et un **double-clic** sur un
  repère y place le curseur : pour les répétitions, ou quand les acteurs sautent une page.
  Déplacer le curseur annule aussi un repère qui allait partir tout seul.
- **Tout en fondu** baisse tous les sons pendant la durée fixée dans les réglages (3 s par
  défaut), même ceux marqués *Ne pas interrompre* : pour un noir ou un entracte.

*Tout arrêter* (Échap) annule aussi les repères sur le point de partir.

### Sur tout l'écran

![La conduite en plein écran](images/fr/cue-screen.png)

**Plein écran** (ou **F11**) montre le repère suivant en gros caractères, avec sa réplique, sa
référence au texte et sa note, ce qui est en cours et les repères qui viennent ensuite. Les
touches fonctionnent comme d'habitude ; F11 de nouveau, ou *Fermer*, revient à la fenêtre.

### Les répétitions

**Reprendre ici** repart du repère sélectionné : tout s'arrête, le curseur va sur ce repère, et les
sons sans fin qu'on devrait entendre à ce moment (la pluie lancée trois repères plus tôt, au
niveau où les repères suivants l'ont laissée) démarrent tout de suite. Les sons qui ont une fin ne
sont pas lancés.

### Un son qui lance les repères

Un [marqueur](04-adjusting-a-sound.fr.md#léditeur-de-forme-donde) dans un son peut lancer un
repère quand le son y arrive : un noir sur le dernier accord, toujours au même endroit. La
conduite continue alors après ce repère, mais ne revient jamais en arrière. Si vous lancez le
repère avec GO avant, le marqueur ne le relance pas.

Un repère avec l'action *Terminer la partie répétée* fait sortir un son de la partie qu'il répète :
la musique attend les acteurs, et GO l'envoie vers sa fin.

## Depuis et vers un tableur

Beaucoup de régisseurs préparent la liste dans un tableur. **Importer CSV…** lit un fichier
CSV (d'Excel, LibreOffice ou Google Sheets ; le séparateur est trouvé tout seul) avec les
colonnes *Number ; Title ; Script ; Note ; Starts ; Wait ; Cue line* (le fichier exporté a cet en-tête en anglais ; *Numéro* est aussi reconnu). *Starts* est vide, `start` ou
`end` (après le départ ou la fin du repère précédent) et *Wait* est en secondes ; la ligne
d'en-tête est facultative. Un repère dont le numéro est déjà dans la liste reçoit le nouveau
texte mais garde ce qu'il fait ; les autres sont ajoutés à la fin. Les boutons d'un repère se
choisissent ensuite avec **Modifier**. **Exporter CSV…** écrit le même tableau : on peut donc
corriger la liste dans le tableur et la réimporter.

## Sur papier et à distance

**PDF…** exporte la liste sous forme de tableau (numéro, repère, texte, ce qu'il fait, départ,
note) pour le régisseur.

Dans les réglages MIDI, *Conduite : GO*, *Conduite : annuler GO*, *Conduite : retour*, *Conduite : avancer* et *Tout en
fondu* peuvent être liés à une pédale ou à un pad.
