<!-- Traduction de 08-settings.md : garder les deux fichiers à jour dans le même commit. -->

# 8. Réglages

[English](08-settings.md) | Français | [Español](08-settings.es.md) | [Português (Brasil)](08-settings.pt.md) · [Sommaire](README.fr.md) · Précédent : [Pilotage MIDI](07-midi.fr.md) · Suivant : [Venir de Jingle Palette](09-coming-from-jingle-palette.fr.md)

Cliquez sur **Réglages** en bas à droite. La fenêtre a sept onglets : **Fonctions**, **Audio**, **Sorties**,
**Conduite**, **Mode spectacle**, **Affichage** et **Boutons de jingles**.

![La fenêtre Réglages](images/fr/settings.png)

## Fonctions

Le premier onglet de la fenêtre des réglages, **Fonctions**, liste les parties du programme
que l'on peut masquer : la conduite, les sons liés, le flux, l'annonce de l'heure, les
jingles permanents, les sorties et la pré-écoute, la fenêtre de volume et d'effets d'un bouton, le MIDI et le mode spectacle. Décochez ce
dont vous ne vous servez pas.

- Une partie masquée disparaît de la fenêtre, et ses touches et ses actions MIDI cessent de
  fonctionner : une touche ne déclenche jamais quelque chose que vous ne voyez pas.
- Rien n'est supprimé. Un projet qui contient des repères, des groupes ou des jingles
  permanents les conserve, et la fenêtre le rappelle sous la partie décochée. Cochez-la à
  nouveau et tout revient.
- **Tout afficher** coche toutes les cases.
- Les options d'une partie désactivée (les touches de la conduite, les lignes de jingles
  permanents) sont grisées dans leurs onglets.

Au tout premier démarrage, le programme demande s'il faut tout afficher ou vous laisser
choisir.

## Audio

- **Sortie audio** : la carte son ou la sortie utilisée. *Périphérique par défaut* suit
  les réglages du système. Si le périphérique choisi est absent, le programme utilise
  celui par défaut et le signale ; sans aucun périphérique, il continue de fonctionner
  sans son.
- **Sortie auxiliaire** : un second périphérique qui reçoit une copie des sons, par
  exemple un câble audio virtuel relié à un encodeur de diffusion, ou un enregistreur.
  Le curseur **Volume** principal ne l'affecte pas : baisser les enceintes du studio ne
  change jamais ce qui est envoyé. **Niveau auxiliaire** règle son propre niveau.
- **Fondu du mixage auto** : le temps que met le mixage auto pour baisser les autres sons.
- **Cible de normalisation** : le niveau sonore, en LUFS, auquel sont amenés les boutons
  normalisés (−23 par défaut).

## Sorties

![L'onglet Sorties](images/fr/settings-outputs.png)

Une sortie est une paire de canaux d'une carte son. En plus de la sortie principale, choisie
dans l'onglet *Audio*, on peut en régler jusqu'à sept : un haut-parleur en coulisses pour un
téléphone qui sonne sur scène, les retours, le hall… La dernière ligne est celle du
**casque**, qui sert à la [pré-écoute](03-playing.fr.md#les-modes).

- **Nom** : le nom affiché dans les menus. Il est libre : *Coulisses*, *Hall*.
- **Carte son** et **Canaux** : où la sortie est branchée. Une carte à quatre ou huit
  sorties peut servir à plusieurs lignes, chacune sur sa paire de canaux.
- **Limiteur** : aucun son ne sort au-dessus de ce niveau. Il est réglé sur −0,1 dB, juste
  de quoi éviter la distorsion de plusieurs sons forts joués ensemble. 0 dB le désactive.
- **Retard** : retient la sortie jusqu'à 500 ms, pour que deux sorties s'entendent ensemble. Une sortie sur une seconde carte son a environ 0,05 à 0,1 s de retard : donnez un retard à la sortie principale et augmentez-le jusqu'à ce que l'écho disparaisse. Laissez 0 quand les sorties ne s'entendent pas en même temps.
- **Secours principal** : quand la carte son de cette sortie n'est pas connectée, ses sons
  vont à la sortie principale au lieu d'être perdus.
- **Secours de la sortie principale** : la carte son qui prend le relais si celle de la
  sortie principale est débranchée pendant un spectacle, jusqu'à son retour.

Ces réglages appartiennent à l'ordinateur, pas au projet. Un projet ne retient que les
numéros des sorties utilisées par ses boutons : sur un autre ordinateur, réglez les mêmes
numéros avec les cartes son qui s'y trouvent.

## Conduite

- **Touche GO** : la touche qui lance le repère suivant (Espace par défaut).
- **Touche Annuler GO** : la touche qui reprend le dernier GO (Retour arrière par défaut).
- **Durée de Tout en fondu** : le temps que met **Tout en fondu** pour tout baisser.

Ces options sont grisées quand la conduite est désactivée dans **Fonctions**.

## Affichage

- **Alerte de fin** : combien de secondes avant la fin l'afficheur et le bouton passent
  au rouge ; 0 désactive l'alerte. **Couleur d'alerte** choisit sa couleur.
- **Format de l'heure** et **Format de la date** : par exemple `HH:mm:ss` et
  `dddd d MMMM yyyy` ; l'**Aperçu** montre le résultat.
- **Afficher le spectre du son dans l'afficheur** : les barres entre le texte et le compte à
  rebours (activé par défaut). Elles disparaissent quand la fenêtre est trop étroite.
- **Garder la fenêtre au premier plan** : utile quand un autre programme tourne sur le
  même écran.
- **Langue** : français, anglais, italien, espagnol, allemand, grec, hongrois, portugais du Brésil ou la langue du système. Le changement s'applique au
  prochain démarrage.
- **Thème de couleurs** : sombre (par défaut, reposant dans un studio en pénombre) ou
  clair (pour une pièce lumineuse). Le changement est immédiat, sans redémarrage.
  L'horloge et le vu-mètre restent sur un écran sombre dans les deux cas.
- **Journal détaillé (chaque appui de bouton)** : le fichier journal note toujours les
  problèmes et les événements utiles ; ceci note aussi chaque bouton appuyé, pour retrouver
  un problème survenu pendant un spectacle (voir [Dépannage](11-troubleshooting.fr.md)).
- **Panneau latéral** : à droite (par défaut) ou à gauche. Le panneau des onglets
  (palettes, heure, flux, projet, groupes) change de côté immédiatement, par exemple pour un
  régisseur gaucher ou selon la disposition du pupitre.
![Réglages, thème clair](images/fr/settings-light.png)
- **Rechercher une nouvelle version au démarrage** : demande à GitHub la dernière
  version publiée et affiche un lien s'il en existe une plus récente. Rien d'autre n'est
  envoyé. La même recherche est disponible à tout moment dans **À propos**.
- **Réglages enregistrés dans** : affiché seulement quand le programme utilise un dossier
  `openjp-data`, par exemple sur une clé USB ; il indique lequel (voir « Tout sur une clé USB »
  au [chapitre 12](12-projects.fr.md)).

## Boutons de jingles

- **Police des libellés**, **Gras** et **Taille maximale des libellés** : les libellés
  rétrécissent dans les petits boutons mais ne dépassent jamais cette taille.
- **Afficher le numéro des boutons** et **Afficher la durée des jingles à l'arrêt** : les
  petits textes dans les coins.
- **Afficher le volume des boutons en % plutôt qu'en dB** : le curseur de volume et le badge
  utilisent le pourcentage du niveau d'origine (100 % vaut 0 dB). Les fichiers ne changent pas.
- **Afficher un curseur de volume sur chaque bouton** : le curseur verrouillable du bord droit.
- **Afficher les indicateurs des boutons sous forme d'icônes** : boucle, mode de lecture,
  point de départ, volume, normalisation, effets et « ne pas interrompre » apparaissent en
  petites icônes sur des disques sombres au lieu de lettres (voir
  [Premiers pas](01-getting-started.fr.md)).
- **Boutons en relief (aspect 3D)** : un dégradé, un liseré clair et une ombre donnent du
  relief aux boutons ; un bouton enfoncé ou en lecture s'enfonce. Décochez pour des boutons plats.
- **Jingles permanents** : aucun, une rangée (6 boutons) ou deux rangées (12 boutons).
