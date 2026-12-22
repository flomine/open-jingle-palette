<!-- Traduction de 07-midi.md : garder les deux fichiers à jour dans le même commit. -->

# 7. Pilotage MIDI

[English](07-midi.md) | Français | [Español](07-midi.es.md) | [Português (Brasil)](07-midi.pt.md) · [Sommaire](README.fr.md) · Précédent : [Top horaire et flux](06-time-announce-and-streams.fr.md) · Suivant : [Réglages](08-settings.fr.md)

> Le bouton **MIDI** peut être masqué : s'il manque, recochez MIDI dans **Réglages → Fonctions** (voir le [chapitre 8](08-settings.fr.md)). Tant que le MIDI est masqué, le port est fermé et aucun message MIDI ne fait rien.

Un clavier MIDI, un contrôleur à pads ou une console avec MIDI peut jouer les boutons :
pratique dans une petite régie, ou pour garder les yeux sur la scène.

![La fenêtre MIDI](images/fr/midi.png)

## Configurer un contrôleur

1. Branchez le contrôleur, puis cliquez sur **MIDI** en bas de la fenêtre.
2. Choisissez-le dans **Entrée MIDI**. La fenêtre confirme qu'elle est à l'écoute ;
   appuyer sur un pad affiche ce qui a été reçu.
3. Dans le tableau, sélectionnez une action, cliquez sur **Apprendre** (ou double-cliquez
   sur l'action), puis appuyez sur la touche, le pad ou le bouton à utiliser. L'action
   suivante est sélectionnée automatiquement : une rangée de pads s'apprend en quelques
   secondes.
4. **Vider** retire le lien sélectionné, **Tout effacer** les retire tous.
5. Cliquez sur **OK** pour garder les liens.

## Ce qui peut être piloté

- **Bouton 1** à **Bouton 30** : les boutons de la palette affichée
- **Jingle permanent H1** à **H12**
- **Tout arrêter**, **Palette suivante**, **Palette précédente**
- **Mixage auto**, **Relance auto**, **Lecture maintenue**, **Mode affectation** et
  **Top horaire** marche/arrêt

Relâcher un pad fait comme relâcher le bouton de la souris : en lecture maintenue (ou
pour un bouton en mode *Lecture tant que maintenu*), le son dure tant que le pad est
enfoncé.

Les notes comme les contrôleurs fonctionnent. Un contrôleur compte comme appuyé à
partir de la valeur 64.

**Les changements de programme choisissent la palette** : une fois coché, le programme 1
affiche la première palette de la liste, le programme 2 la deuxième, et ainsi de suite.

## Bon à savoir

- Branchez le contrôleur avant d'ouvrir la fenêtre MIDI, sinon choisissez-le à nouveau
  dans la liste.
- Les liens sont gardés, et la même entrée est ouverte au prochain démarrage.
- Tant que la fenêtre MIDI est ouverte, le contrôleur ne joue rien.
