<!-- Traduction de 04-adjusting-a-sound.md : garder les deux fichiers à jour dans le même commit. -->

# 4. Régler un son

[English](04-adjusting-a-sound.md) | Français | [Español](04-adjusting-a-sound.es.md) | [Português (Brasil)](04-adjusting-a-sound.pt.md) · [Sommaire](README.fr.md) · Précédent : [Jouer](03-playing.fr.md) · Suivant : [Palettes et jingles permanents](05-palettes-and-hot-jingles.fr.md)

Tous ces réglages appartiennent à un bouton et sont enregistrés avec la palette.

## Volume et effets

Faites un clic droit sur un bouton et choisissez **Volume et effets…** :

![La fenêtre Volume et effets](images/fr/effects.png)

Le volume est en haut de la fenêtre ; les effets sont dans des onglets (*Tonalité*, *Espace*,
*Dynamique*, *Distorsion*, *Panoramique et fondus*, *Vitesse*, *Lecture*).

- **Préréglage** (sous le volume) : *Téléphone*, *Derrière une porte*, *Mégaphone*, *Cathédrale*
  ou *Petite pièce*. Un préréglage remplace l'égaliseur, les filtres, le compresseur, le limiteur,
  la distorsion, le bit crusher, la réverbération et l'écho par des réglages tout faits, que vous
  pouvez ensuite ajuster. Le volume, le panoramique, les fondus, la vitesse et les réglages de
  l'onglet *Lecture* sont conservés. **Annuler** défait le changement.
- **Volume** : de −40 à +12 dB ; 0 dB laisse le fichier tel quel.
- Onglet **Tonalité**, **Égaliseur** : sept bandes de 63 Hz à 16 kHz, ±12 dB chacune. **À plat** les remet
  à zéro.
- Onglet **Panoramique et fondus** :
  - *Panoramique* déplace le son vers la gauche ou vers la droite (0 est le centre et
    laisse le son tel quel) ;
  - *Largeur stéréo* : 100 % laisse le son tel quel, 0 % (*Mono*) mélange les deux côtés, pour
    vérifier le rendu sur un récepteur mono, et jusqu'à 200 % le son est élargi ;
  - *Fondu d'entrée* fait monter le son depuis le silence quand il démarre, et *Fondu de
    sortie* le fait descendre jusqu'au silence avant sa fin, de 0 à 30 secondes. Un son en
    boucle ne fait son fondu d'entrée que la première fois et jamais de fondu de sortie ;
  - *Courbe* est la forme des fondus : *Linéaire*, *Logarithmique* (rapide au début puis
    lente, proche de l'oreille) ou *Courbe en S* (lente aux deux bouts).
- Onglet **Tonalité**, **Filtres** : un filtre *passe-haut* coupe les sons graves (une voix
  mince et lointaine, comme au téléphone ou au talkie-walkie) et un filtre *passe-bas* coupe
  les sons aigus (un son étouffé, comme entendu depuis la pièce voisine). Chacun a une
  fréquence (passe-haut : de 20 Hz à 2 kHz, passe-bas : de 500 Hz à 20 kHz) et est
  *Désactivé* au bout de son curseur. La pente est raide, 24 dB par octave, et on peut utiliser
  les deux ensemble pour ne garder qu'une bande.
- Onglet **Dynamique**, **Compresseur** : il baisse le son quand il dépasse le *Seuil*, ce qui
  égalise le niveau d'un jingle parlé ou d'une ambiance. Le *Rapport* dit à quel point (4:1
  transforme 4 dB au-dessus du seuil en 1 dB), l'*Attaque* la vitesse à laquelle le son est
  baissé, le *Relâchement* la vitesse à laquelle il revient, et le *Gain de compensation*
  relève l'ensemble ensuite. Il est désactivé quand le seuil est tout à droite. Les deux
  canaux sont baissés ensemble, l'image stéréo ne bouge donc pas.
- Onglet **Dynamique**, **Limiteur** : rien ne dépasse le *Plafond*. Il agit tout de suite, aucun
  pic ne passe, et il est le dernier maillon de la chaîne, après la réverbération. Il est
  désactivé tout à droite.
- Onglet **Distorsion**, **Distorsion** : la *Saturation* (0 % la désactive) amplifie le son et
  l'arrondit, comme un ampli saturé ou un haut-parleur abîmé.
- Onglet **Distorsion**, **Bit crusher** : la *Profondeur de bits* et la *Fréquence
  d'échantillonnage* rendent le son plus grossier, comme un vieil appareil numérique ou une voix de
  robot. Les deux sont désactivés tout à droite. Il passe avant le compresseur dans la chaîne.
- Onglet **Espace**, **Réverbération** : *Dosage* (0 % la désactive), *Taille de la pièce* et
  *Amortissement*.
- Onglet **Espace**, **Écho** : *Dosage* (0 % le désactive), *Durée de l'écho* (de 20 ms à
  1,5 s, le temps entre le son et son écho) et *Répétitions* (la part de chaque écho qui
  revient, jusqu'à 90 % : plus elle est grande, plus l'écho dure). Chaque écho est plus doux
  que le précédent.
- Onglet **Vitesse** :
  - *Tempo* rend le son plus rapide ou plus lent sans changer sa hauteur ;
  - *Hauteur* le rend plus aigu ou plus grave, en demi-tons, sans changer son tempo ;
  - *Vitesse de lecture* change les deux ensemble, comme une platine.

  Les comptes à rebours indiquent la durée réelle, vitesse comprise.
- Onglet **Lecture**, **À l'envers** : joue le son de sa fin vers son début. Le son est gardé en
  mémoire pendant la lecture : cela fonctionne pour des fichiers de 3 minutes au plus, pas pour
  un flux. Le changement s'entend à la lecture suivante.
- Onglet **Lecture**, **Boucle sans coupure** : le *Fondu enchaîné* mélange la fin d'un son en
  boucle avec son début, pour que la jonction ne s'entende pas (utile pour les ambiances et les
  lits musicaux). Chaque boucle est raccourcie de la durée du fondu, limitée au tiers du son. Il
  n'agit que sur un bouton en boucle et est désactivé tout à gauche.
- Onglet **Lecture**, **Variation aléatoire** : la *Hauteur* (jusqu'à ± 3 demi-tons) et le *Volume*
  (jusqu'à ± 6 dB) changent d'une quantité aléatoire à chaque lecture, pour qu'un son répété,
  comme des pas ou des applaudissements, ne sonne pas exactement pareil à chaque fois. Les deux sont
  désactivés tout à gauche.

Les changements s'entendent immédiatement pendant la lecture ; ceux de vitesse prennent
environ une seconde. **Lecture / Arrêt** joue le bouton sans quitter la fenêtre.
**Tout réinitialiser** revient au son d'origine, **Annuler** oublie les changements,
**OK** les garde.

Avec **Afficher le volume des boutons en % plutôt qu'en dB** (Réglages), le curseur
travaille en pourcentage du niveau d'origine : 100 % vaut 0 dB, 50 % environ −6 dB, jusqu'à
400 %.

Les boutons avec un volume propre affichent **dB** (ou **%**), ceux avec des effets **FX**.

## L'éditeur de forme d'onde

![La fenêtre de forme d'onde](images/fr/waveform.png)

**Forme d'onde…** dans le menu du bouton montre la forme du son et permet de tout régler à
l'œil plutôt qu'en saisissant des secondes :

- les poignées de **début** (verte) et de **fin** (rouge) coupent le début et la fin : ce qui
  est en dehors est assombri. Mettre la fin tout au bout du fichier signifie « jouer
  jusqu'à la fin » ;
- la poignée de **décalage** (jaune, moitié basse) règle le retard de la première lecture ;
- les poignées de **fondu d'entrée** et de **fondu de sortie** (bleues, moitié haute) règlent
  les fondus, et la courbe choisie dans *Volume et effets…* est dessinée sur la forme
  d'onde ;
- la **molette** zoome autour du pointeur, **Maj + molette** fait défiler, et les boutons
  sous la forme d'onde zooment, affichent tout le son ou seulement la partie jouée.

Sous la forme d'onde :

- **Répéter une partie du son** ajoute deux poignées violettes. Ce qui est entre les deux est joué
  autant de fois que vous l'indiquez, puis le son continue. Avec **0**, la partie est répétée
  jusqu'à ce que quelque chose la termine : un repère de la conduite ou un groupe avec l'action
  *Terminer la partie répétée*, ou la même ligne du menu du bouton. Le passage en cours est
  d'abord joué jusqu'au bout : la musique reste en mesure. Une introduction peut ainsi durer
  aussi longtemps que les acteurs en ont besoin, puis la fin s'enchaîne. La partie répétée
  remplace *En boucle* ;
- **Ajouter un marqueur** place un marqueur là où le son est lu. Donnez-lui un temps, un nom et
  le **repère lancé** : quand le son y arrive, ce repère de la [conduite](14-cue-list.fr.md) part
  tout seul. Un marqueur sans repère n'est qu'un point de référence.

*Lecture / Arrêt* arrête le son s'il est en cours ; sinon il joue le bouton au casque s'il est réglé ([chapitre 8](08-settings.fr.md)),
sinon sur la sortie principale ; chaque changement s'entend tout de suite, et un curseur blanc suit la lecture. *Annuler* remet les valeurs
précédentes. La forme d'onde n'est disponible que pour les fichiers locaux.

## Point de départ

**Point de départ…** saute le début du son : un silence, un décompte, une longue
introduction. Indiquez le nombre de secondes. Pendant la lecture, le menu propose aussi
**Démarrer ici**, qui reprend la position actuelle.

Les boucles reviennent au point de départ, pas au début du fichier. Le bouton affiche
**DÉB**.

## Point de fin

**Point de fin…** coupe la fin du son : une longue queue, un silence, une conclusion
indésirable. Indiquez le nombre de secondes, comptées depuis le début du fichier (0 joue
jusqu'au bout). Pendant la lecture, le menu propose aussi **Arrêter ici**, qui reprend la
position actuelle. Le changement s'applique au prochain démarrage du son. Les boucles
reviennent aussi au départ quand elles atteignent le point de fin.

## Décalage

**Décalage…** fait démarrer le son un peu plus tard que son point de départ, la première
fois seulement. Il est séparé du point de départ pour que les boucles gardent toute la
région découpée : la première lecture commence après le décalage, puis chaque boucle
revient au point de départ. Par exemple, avec un point de départ de 2 s et un décalage de
1 s, le son commence à 3 s et les boucles reviennent à 2 s.

## Le curseur de volume

Chaque bouton porte un fin curseur de volume sur son bord droit, avec un cadenas au-dessus.
Il est d'abord **verrouillé**, pour qu'un contact ou un coup de molette malheureux ne
change jamais un niveau pendant une émission : un clic sur un curseur verrouillé joue
simplement le bouton. **Clic droit sur le curseur** pour le déverrouiller (le cadenas
s'ouvre et la poignée s'allume), puis faites-le glisser ou utilisez la molette dessus
(un demi-décibel par cran) ; le trait marque 0 dB, le niveau d'origine. Un nouveau clic
droit le reverrouille. Il règle le même volume que *Volume et effets…*. On peut le
masquer dans les réglages.

## Normaliser le niveau

Les sons viennent de partout et ont rarement le même niveau sonore. **Normaliser le
niveau** (dans le menu du bouton) amène le son à une cible commune, mesurée comme le font
les diffuseurs (EBU R128, en LUFS), en plus du volume propre au bouton. La première fois,
le programme mesure le fichier en arrière-plan (la barre d'état indique l'avancement) et
garde le résultat dans la bibliothèque : les lectures suivantes sont immédiates. Le bouton
affiche **LU** tant qu'il est normalisé.

Pour le faire sur toute une palette d'un coup, utilisez **Normaliser la palette** dans
l'onglet *Palettes* ; un nouveau clic désactive la normalisation. La cible se règle dans
les réglages (−23 LUFS par défaut, la norme européenne de diffusion). Un fichier muet, ou
illisible, reste inchangé.

## Boucle

**En boucle** (dans le menu) rejoue le son sans fin jusqu'à ce qu'on l'arrête : idéal
pour les ambiances et les fonds musicaux. Le bouton affiche **⟳** et l'afficheur
*BOUCLE*.

## Plusieurs sons sur un bouton

![Les sons d'un bouton](images/fr/sound-list.png)

**Plusieurs sons…** dans le menu du bouton met plus d'un son sur le bouton. Un appui :

- **les joue tous, l'un après l'autre** : une liste de lecture, pour la musique avant le spectacle
  ou pendant l'entracte. Le **fondu enchaîné** superpose la fin de chaque son et le début du
  suivant ; sur *Aucun*, ils se suivent sans trou. Avec *En boucle*, la liste recommence après le
  dernier. Les fondus d'entrée et de sortie du bouton sont ceux de la liste entière ;
- ou **en joue un, tiré au hasard**, jamais deux fois de suite le même : des pas, des coups à la
  porte ou des rires qui n'ont pas l'air enregistrés. Avec *En boucle*, c'est le son tiré qui se
  répète.

Le volume, les effets et les sorties du bouton valent pour tous ses sons ; le début, la fin, le
décalage, la partie répétée et les marqueurs appartiennent au premier. *Normaliser le niveau*
mesure chaque son. Un fichier absent ou illisible est sauté. Le bouton affiche **♫** (**?** pour
un tirage au hasard) et le nombre de sons, et l'afficheur nomme celui qui joue.

## Mode de lecture

**Mode de lecture** donne au bouton son propre comportement, quels que soient les
boutons de mode principaux :

![Le menu Mode de lecture](images/fr/play-mode-menu.png)

- **Suivre les boutons principaux** (par défaut) : relance auto et lecture maintenue
  décident.
- **Nouvel appui : arrêt** (badge **STOP**).
- **Nouvel appui : relance** (badge **REL**).
- **Lecture tant que maintenu** (badge **MAINT**) : pour un son qui doit durer exactement
  le temps d'un geste.

**Ne pas interrompre (ignore les appuis et le mixage auto)** (badge **PROT.**) protège
un son : un nouvel appui ne fait rien et le mixage auto ne le baisse pas. Seuls
**Arrêter** dans son menu, **Tout arrêter** ou la fin du son l'arrêtent. Utile pour une
ambiance qui doit survivre aux bruitages joués par-dessus.
