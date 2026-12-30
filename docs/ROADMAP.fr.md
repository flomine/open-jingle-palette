<!-- Traduction de ROADMAP.md : garder les deux fichiers à jour dans le même commit. -->

# Feuille de route

[English](ROADMAP.md) | Français | [Español](ROADMAP.es.md) | [Português (Brasil)](ROADMAP.pt.md)

Cette feuille de route décrit la direction que prend Open Jingle Palette. Elle s'adresse
aux studios de radio comme aux troupes de théâtre, qui doivent mener le son d'un
spectacle depuis une conduite, sans droit à l'erreur.

Les versions suivent la [gestion sémantique de version](https://semver.org/lang/fr/) :
une version mineure (1.x) ajoute des fonctions et ouvre toujours les fichiers des versions
1.x précédentes ; une version corrective (1.x.y) ne fait que corriger des bugs ; la 2.0
n'arrivera que si un changement casse la compatibilité.

État : ✅ fait · 🚧 en cours · ⬜ prévu

---

## 1.0 — Première version publique

Toutes les fonctions de Jingle Palette 4.4.5, plus les ajouts ci-dessous, testées sur du
vrai matériel. Les pré-versions sont publiées sous la forme `1.0.0-beta.N`.

### Déjà dans le code ✅

- Palettes de 30 boutons, liste des palettes, importation des fichiers `palette.ini` de
  Jingle Palette
- Mixage auto, relance auto, lecture maintenue ; boucle, pause et reprise
- Mode de lecture par bouton et protection contre l'arrêt
- Point de départ par bouton
- Effets par bouton : volume, égaliseur 7 bandes, réverbération, tempo, hauteur et vitesse
- Couleurs et libellés personnalisés, réglage de la police et de la taille des libellés
- Jingles permanents (une ou deux rangées toujours visibles)
- Top horaire, flux réseau
- Afficheur avec compte à rebours et alerte de fin, horloge, date, semaine ; VU-mètre stéréo
- Sortie auxiliaire pour un encodeur de diffusion
- Pilotage MIDI par apprentissage
- Recherche de mise à jour, interface en français et en anglais
- Versions Linux (AppImage) et Windows, publiées à chaque tag `v*`

---

## 1.1 — Grille réglable et édition des boutons

Les palettes ne sont plus limitées à 30 boutons, et les boutons se réorganisent librement.

### Grille réglable

- [x] Nombre de rangées par palette, de 1 à 12, avec des boutons **+ rangée** et
      **− rangée** et les mêmes commandes dans le menu du clic droit de la grille
- [x] Insérer ou supprimer une rangée à n'importe quelle position ; les rangées
      suivantes se décalent avec elle
- [x] Nombre de colonnes par palette (par exemple 4, 6 ou 8), pour les écrans tactiles et
      les petits portables
- [x] **Sécurité :** une rangée ou une colonne qui contient au moins un son affecté ne
      peut pas être supprimée. Le programme indique les boutons concernés (« Rangée 4 :
      boutons 19 et 22 affectés ») et propose d'abord de les déplacer vers des boutons
      libres
- [x] Les anciennes palettes s'ouvrent en 5 rangées de 6 boutons ; le fichier des
      palettes garde un numéro de format pour que les anciens fichiers restent lisibles
- [x] L'apprentissage MIDI et les raccourcis clavier couvrent les boutons supplémentaires

### Copier, coller et déplacer

- [x] Copier et coller un bouton avec tous ses réglages (son, libellé, couleur, volume,
      effets, point de départ, mode de lecture) : menu du clic droit et Ctrl+C / Ctrl+V
- [x] Coller dans une autre palette ou dans les jingles permanents
- [x] Glisser-déposer pour déplacer un bouton (échange avec la case visée), Ctrl+glisser
      pour le copier. Un simple appui joue tout de suite : le glissement commence avec
      **Maj** (déplacer) ou **Ctrl** (copier) maintenu
- [x] **Coller les réglages seulement :** appliquer le volume, les effets et la couleur
      d'un bouton à d'autres sans changer leurs sons
- [x] **Sécurité :** coller sur un bouton déjà affecté demande une confirmation ; rien ne
      peut être modifié pendant que le bouton est à l'antenne ou que le mode spectacle
      est actif (voir 1.8)
- [x] Annulation de ces opérations (voir 1.8)

### Interface

- [x] **Thème clair** en plus du thème sombre, choisi dans les réglages et appliqué
      immédiatement
- [x] **Indicateurs de coin en icônes** à la place des lettres, sur des disques sombres, et
      encre choisie pour son contraste avec la couleur de chaque bouton
- [x] **Panneau latéral à gauche ou à droite**, au choix dans les réglages
- [x] Interface plus soignée : titres de section, champs, curseurs, menus, infobulles et
      barres de défilement

---

## 1.2 — Projets

Un spectacle devient un projet autonome, qu'on peut déplacer sur un autre ordinateur.

- [x] **Fichier projet** par spectacle, avec ses palettes, ses jingles permanents, ses
      conduites et ses réglages
- [x] **Dossier racine des sons** par projet : les sons qu'il contient sont enregistrés
      avec des chemins relatifs à ce dossier, donc tout le projet peut être déplacé (clé
      USB, autre PC, autre système d'exploitation)
- [x] Liste des projets récents ; ouverture du dernier projet au démarrage
- [x] **Relocalisation des fichiers manquants :** une fenêtre liste les sons introuvables
      et les cherche dans un dossier choisi, par nom, puis par taille et empreinte du
      contenu pour distinguer les fichiers homonymes ; un seul choix peut relocaliser
      tous les fichiers d'un dossier déplacé
- [x] **Rassembler le projet :** copier tous les sons utilisés dans le dossier du projet,
      pour emporter un spectacle complet dans un seul dossier
- [x] Importer les palettes actuelles dans un premier projet (migration depuis la 1.1)

---

## 1.3 — Édition des sons

Un contrôle précis du début et de la fin de chaque son.

- [x] **Éditeur de forme d'onde** pour chaque bouton, avec zoom et curseur de lecture
- [x] **Découpe :** points d'entrée et de sortie (couper le début et/ou la fin)
- [x] **Décalage (offset) :** démarrer un peu après le point d'entrée, réglé séparément de
      la découpe pour que les boucles utilisent toujours la zone découpée
- [x] **Fondu d'entrée et de sortie** par bouton, avec choix de la courbe (linéaire,
      logarithmique, en S)
- [x] **Curseur de volume sur chaque bouton**, verrouillé par défaut ; le clic droit le
      verrouille ou le déverrouille, et un cadenas indique son état ; verrouillé, il
      ignore la souris et la molette
- [x] **Normalisation du volume** (EBU R128) par bouton ou pour toute une palette, pour
      que tous les sons partent au même niveau
- [x] Panoramique (gauche / droite)
- [x] Interface en **italien, espagnol, allemand, grec et hongrois**, en plus du français et de l'anglais
- [x] Écoute dans l'éditeur sur la sortie de pré-écoute (voir 1.9)

---

## 1.4 — Sons liés

Un seul appui lance toute une séquence de sons.

- [x] **Groupes :** lier deux boutons ou plus ; appuyer sur l'un d'eux (ou sur un bouton
      de groupe) les lance tous
- [x] Chaque membre a son propre **délai**, son volume et ses effets (par exemple :
      tonnerre, pluie 2 s plus tard, porte qui claque à 5 s)
- [x] **Actions sur les autres sons :** une étape d'un groupe peut arrêter un son,
      l'amener en fondu à un niveau donné (une ambiance à −12 dB), le baisser jusqu'au
      silence ou le relancer
- [x] Arrêter un groupe arrête tous ses membres, en attente ou en lecture
- [x] Les boutons liés affichent un badge avec le nom du groupe
- [x] Un groupe peut contenir des jingles permanents et des sons d'autres palettes du
      projet
- [x] **Atténuation automatique (ducking) :** pendant que ce son joue, les autres sons (tous,
      ceux de sa palette, ou les membres d'un groupe choisi) sont baissés d'une valeur donnée
      puis remontent ensuite (une voix sur un fond musical)

### Diagnostic

Pour signaler et corriger plus facilement les problèmes.

- [x] **Fichier journal** (`openjp.log`) dans le dossier de données du programme, renouvelé
      à chaque lancement, avec les dernières exécutions conservées : version, système,
      versions de Qt et de FFmpeg, périphériques audio et MIDI, puis les événements utiles
      (fichiers introuvables ou illisibles, périphérique audio ouvert ou refusé, projets
      ouverts et enregistrés, mesures en échec, flux déconnectés) et les messages d'erreur
      de Qt et de FFmpeg
- [x] Option **Journal détaillé** dans les réglages, éteinte par défaut : chaque appui de
      bouton et chaque démarrage et arrêt de son, pour reproduire un problème survenu
      pendant un spectacle
- [x] Dans la fenêtre À propos : **Ouvrir le dossier du journal** et **Copier les
      informations de diagnostic** à coller dans un rapport de bogue
- [x] Rien de personnel dans le journal (le dossier personnel est remplacé par `~`) et rien
      n'est jamais envoyé automatiquement : c'est l'utilisateur qui choisit de le partager
- [x] Une section « Signaler un problème » dans le chapitre de dépannage du manuel

---

## 1.5 — Davantage d'effets

Plus de façons de façonner le son de chaque bouton, pour la radio et le théâtre. Tous les
effets sont propres à chaque bouton et utilisent la chaîne d'effets et la fenêtre d'effets
existantes.

- [x] **Préréglages d'effets :** un clic pour « téléphone », « derrière une porte »,
      « mégaphone », « cathédrale », « petite pièce » ; construits à partir de l'égaliseur
      et de la réverbération existants, puis réglables
- [x] **Filtres passe-haut et passe-bas** avec une fréquence réglable (son étouffé de la
      pièce voisine, voix de téléphone ou de talkie-walkie)
- [x] **Écho / retard :** durée, répétitions et mixage
- [x] **Compresseur / limiteur** pour égaliser le niveau des jingles parlés et des
      ambiances
- [x] **Variation aléatoire :** une hauteur ou un volume légèrement différent à chaque
      lecture, pour les sons répétés comme des pas, des applaudissements ou des portes
- [x] **Lecture à l'envers**
- [x] **Distorsion / bit crusher** (vieille radio, haut-parleur abîmé, voix de robot)
- [x] **Mono et largeur stéréo**, pour vérifier un mixage sur un système mono
- [x] **Boucle sans coupure :** fondu enchaîné entre la fin et le début d'un son en boucle

---

## 1.6 — Conduite son

Mener un spectacle depuis une liste numérotée qui suit le texte, avec un seul bouton
**GO**. C'est ainsi que se pilote habituellement le son au théâtre.

- [x] **Conduite** par projet : événements numérotés (« Q12 — entrée du facteur ») avec
      une note pour le régisseur et la page ou la réplique du texte
- [x] Un événement est un bouton, un groupe (1.4) ou une liste d'actions (lire, arrêter,
      fondu, régler le volume)
- [x] Grand bouton et touche **GO** (Espace par défaut) ; affiche l'événement en cours et
      le suivant
- [x] **Enchaînement automatique :** un événement peut partir de lui-même à la fin du
      précédent, ou après un délai
- [x] Reculer ou avancer le curseur sans rien jouer ; aller directement à un événement
      pour les répétitions
- [x] **Fondu général :** tout baisser sur une durée choisie, pour un noir ou un entracte
- [x] Imprimer ou exporter la conduite (PDF) pour le régisseur général
- [x] **Tableur :** importer et exporter la conduite en CSV
- [x] **Annuler GO :** reprendre un GO tiré par erreur
- [x] GO, retour et fondu général pilotables en MIDI et à distance

---

## 1.7 — Fonctions : seulement ce dont on a besoin

Les radios et les théâtres n'utilisent pas les mêmes parties du programme. Un animateur
radio n'a pas besoin de la conduite, un régisseur n'a pas besoin de l'annonce de l'heure.
Chacun devrait ne voir que les fonctions dont il se sert.

- [x] Onglet **Fonctions** dans les réglages : un interrupteur par partie (conduite,
      sons liés, flux, annonce de l'heure, jingles permanents, volume et effets, MIDI) ;
      une partie masquée disparaît de la fenêtre et rien n'est perdu, les données restent
      dans le fichier
- [x] Une question au premier démarrage : tout afficher, ou choisir les fonctions
- [x] Une partie masquée désactive aussi ses raccourcis clavier et ses actions MIDI, pour
      qu'une touche ne déclenche jamais quelque chose qu'on ne voit pas
- [x] Une partie masquée qui contient encore des données (repères, groupes, jingles
      permanents) le signale dans la fenêtre
- [x] La fenêtre des réglages est répartie en onglets (Fonctions, Audio, Conduite, Affichage,
      Boutons de jingles), et les options d'une partie masquée sont grisées
- [x] Un **afficheur** plus vivant : compte à rebours et heure à sept segments, barre
      d'avancement, temps écoulé et durée totale, nombre de sons à l'antenne, repère que
      GO lancerait ensuite, et des barres de spectre animées
- [ ] Profils prêts à l'emploi (radio, théâtre…), quand des gens qui y travaillent auront
      dit ce qu'ils masquent ; pour l'instant chacun coche ce qu'il utilise

---

## 1.8 — Sécurité en représentation

Rien ne doit mal tourner pendant une représentation.

- [x] **Mode spectacle :** verrouille toute modification (affecter, supprimer, déplacer,
      coller, réglages) ; seul le jeu reste possible ; déverrouillage par un appui long
      ou un code
- [x] **Sauvegarde automatique** après chaque modification, avec historique :
      annuler / rétablir
- [x] **Reprise après plantage :** rouvrir le projet dans son état, avec un rapport de ce
      qui s'est passé
- [x] **Vérification avant spectacle :** un bouton vérifie que chaque son du projet existe
      et se décode, et que les sorties audio répondent
- [x] **Reconnexion de la carte son :** si une carte son USB disparaît puis revient, la
      lecture reprend dessus sans redémarrer le programme
- [x] **Préchargement :** charger tout un projet en mémoire (un spectacle utilise en
      général quelques dizaines de sons) pour qu'aucun accès disque n'ait lieu pendant
      le jeu
- [x] Avertissement clair quand un son ne peut pas être lu, sans arrêter les autres
- [x] **Réglages dans un dossier dédié :** garder les réglages du programme dans un
      dossier de son choix, par exemple sur une clé USB, partagé par la version portable
      Windows et l'AppImage Linux

---

## 1.9 — Écoute et sorties

- [x] **Pré-écoute** au casque sur une seconde sortie, sans rien envoyer en salle
- [x] **Sorties multiples :** envoyer chaque bouton, groupe ou événement vers des sorties
      ou des canaux choisis (façade, retours, enceinte en coulisse pour une sonnerie de
      téléphone « réelle »)
- [x] VU-mètre par sortie
- [x] Volume et limiteur par sortie
- [x] Si une carte son disparaît, ses sons vont à la sortie principale ou à une carte de secours
- [x] **Lecture / pause du lecteur de l'ordinateur :** un bouton qui fait ce que fait la
      touche multimédia d'un clavier, pour mettre en pause et relancer la musique d'un autre
      programme

---

## 1.10 — Conduite avancée

- [x] **Points de boucle** à l'intérieur d'un son, avec un nombre de répétitions
- [x] **Sortie de boucle :** au GO, la boucle en cours se termine, puis le son continue
- [x] **Marqueurs** dans un son, qui lancent un repère
- [x] **Reprise en répétition :** repartir de n'importe quel repère, avec les ambiances qui
      devraient tourner à ce moment-là
- [x] **Conduite en plein écran :** la réplique et les notes en gros caractères
- [x] **Liste de lecture** sur un bouton, avec un fondu enchaîné entre les sons
- [x] **Tirage au hasard** entre plusieurs sons sur un bouton

---

## 1.11 — Une nouvelle interface

Les fenêtres sont réécrites avec un outil plus moderne (Qt Quick), avec un nouveau look. La
partie du programme qui joue les sons ne change pas, et les projets s'ouvrent tels quels.
Cette version n'ajoute aucune autre fonction : tout ce que fait la 1.10 doit d'abord
marcher dans la nouvelle interface.

- [ ] **Vue Régie :** la grille de boutons, les palettes en onglets et la conduite à côté.
      Le programme s'ouvre sur cette vue
- [ ] **Vue Spectacle (F11, facultative) :** la conduite en gros caractères, avec un très
      grand bouton GO, les sons en lecture et les notes, lisible de loin et dans le noir
- [ ] **Boutons en relief**, qui s'enfoncent pendant la lecture, chacun avec son petit
      curseur de volume vertical et son cadenas
- [ ] L'afficheur vert à sept segments, les barres de spectre et le vumètre sont conservés
- [ ] Toutes les fenêtres dans le nouveau look : forme d'onde, effets, conduite, projets,
      sorties, réglages
- [ ] **Prête pour les écrans tactiles :** des cibles plus grandes, et tous les menus
      accessibles sans clic droit
- [ ] Les raccourcis clavier, le MIDI, les langues, les thèmes clair et sombre et le mode
      spectacle sont conservés
- [ ] Une version bêta, proposée à côté de l'interface actuelle avant de la remplacer

---

## 1.12 — Android

Le programme lui-même sur une tablette, puis sur un téléphone : c'est l'appareil qui joue
les sons, sans ordinateur.

- [ ] **Tablette :** la même interface, adaptée aux doigts
- [ ] **Téléphone :** une disposition plus simple, avec moins de boutons à l'écran
- [ ] Ouvrir sur la tablette un spectacle préparé sur l'ordinateur, avec tous ses sons
- [ ] Les sons continuent écran éteint ou quand une autre application est au premier plan
- [ ] Délai au déclenchement mesuré sur plusieurs appareils, en haut-parleur, au casque et
      avec une carte son USB
- [ ] Sorties multiples et pré-écoute, quand l'appareil le permet

---

## 1.13 — Pilotage, contrôleurs et partage

Le programme envoie des ordres aux logiciels de lumière et de vidéo, et répond à davantage
de contrôleurs.

- [ ] **Envoi de messages OSC et MIDI** depuis un bouton ou un repère
- [ ] **Modèles prêts à l'emploi** pour QLC+ (lumière) et OBS (vidéo)
- [ ] **Stream Deck**, d'abord par Bitfocus Companion
- [ ] Pilotage **OSC**, pour les consoles lumière et les contrôleurs de spectacle
- [ ] **Raccourci clavier par bouton**
- [ ] Prise en charge d'une pédale USB (comme clavier ou périphérique MIDI)
- [ ] Retour MIDI facultatif pour allumer les pads d'un contrôleur

### Partage

Un spectacle préparé une fois, puis porté sur tous les ordinateurs de l'équipe. Les sons sont
toujours joués depuis une copie locale.

- [ ] **Actualiser depuis un dossier partagé :** mettre à jour la copie locale d'un projet et
      de ses sons depuis un dossier synchronisé par un autre programme (Google Drive, Dropbox,
      Nextcloud) ou depuis une clé USB
- [ ] **WebDAV :** la même chose depuis un serveur WebDAV (Nextcloud, de nombreux disques
      réseau)
- [ ] **Importer un projet depuis une adresse web**, pour distribuer une régie toute prête

---

## 1.14 — Télécommande et comédiens

Les sons peuvent être déclenchés loin de l'ordinateur : par le régisseur depuis les
coulisses, ou par un comédien sur scène (une sonnerie de téléphone, une sonnette, un coup
de feu qui doit coïncider exactement avec le geste).

### Télécommande du régisseur

- [ ] **Télécommande web :** une page servie sur le réseau local pour lancer GO, les
      boutons et le fondu général depuis un téléphone ou une tablette en coulisse

### Déclenchement par les comédiens

- [ ] **Page comédien :** une page web sur téléphone avec un à quatre très grands
      boutons, chacun lié à un son, un groupe ou un événement choisi ; utilisable sans
      regarder l'écran, avec une vibration quand le son part
- [ ] **Télécommandes sans fil :** les télécommandes de présentation Bluetooth et les
      déclencheurs photo envoient des touches de clavier ; chaque touche peut être liée à
      un son (voir les raccourcis clavier de la 1.13), si bien qu'une télécommande cachée
      dans une poche ou un accessoire devient un déclencheur
- [ ] **Boutons bricolés :** un simple message HTTP ou OSC (par exemple envoyé par un
      bouton Wi-Fi ESP32 caché dans un accessoire) peut déclencher un son
- [ ] **Sécurité des déclencheurs des comédiens :**
  - chaque déclencheur n'atteint que les sons qui lui sont liés, jamais le reste du
    spectacle
  - le régisseur **arme** chaque déclencheur pour la scène où il sert et voit quand il
    est utilisé ; un déclencheur désarmé ne fait rien
  - protection contre les doubles appuis (temps mort réglable)
  - les déclencheurs fonctionnent aussi en mode spectacle, qui ne verrouille que la
    modification
  - l'accès aux pages web est protégé par un code affiché chez le régisseur

---

## 1.15 — Bibliothèque et antenne

Trouver un son rapidement, et automatiser davantage l'antenne.

- [ ] **Bibliothèque de sons :** parcourir les dossiers de bruitages et d'ambiances, avec
      mots-clés, favoris et recherche instantanée ; glisser un son sur un bouton ;
      l'écouter sur la sortie de pré-écoute
- [ ] **Chercher des sons sur Freesound** et les placer sur un bouton, en conservant le nom de
      l'auteur et la licence
- [ ] **Fiche des crédits :** l'auteur et la licence de chaque son d'un spectacle, à
      exporter
- [ ] **Programmation horaire :** lancer n'importe quel bouton aux heures et aux jours
      choisis
- [ ] **Point d'enchaînement** dans un son : le suivant démarre un peu avant la fin
- [ ] **Journal de diffusion**, à exporter

---

## 1.16 — Image et vidéo simples

Un seul écran pour le public, sans effets complexes.

- [ ] Afficher une image, une vidéo ou un texte en plein écran sur un second écran
- [ ] Fondu d'entrée, de sortie et au noir
- [ ] Lancement depuis un bouton ou un repère, avec le son envoyé sur la sortie choisie
- [ ] Un écran noir au repos, pour que le public ne voie jamais le bureau

---

## En continu : performance et stabilité

Ces points avancent en parallèle des versions ci-dessus.

- [ ] Priorité temps réel pour le fil audio quand le système le permet
- [x] Journal des événements et des décrochages audio, facile à joindre à un rapport de bug
- [ ] Tests automatiques étendus aux nouvelles fonctions ; tests lancés sous Linux et
      Windows à chaque modification
- [ ] Mesurer et réduire la latence de démarrage et la mémoire utilisée avec de grandes
      palettes
- [ ] Paquets : AUR, Flathub (un installeur Windows et un fichier Flatpak sont déjà publiés
      avec chaque version)
- [ ] macOS : tester sur de vrais Mac et sortir de la bêta, version Intel, signature par Apple
      (l'image disque Apple silicon est déjà produite à chaque version, en bêta)
- [ ] Un projet de démonstration avec des sons libres

---

## Idées pour plus tard

Pas encore planifiées ; vos retours sont les bienvenus.

- Timecode (LTC / MIDI timecode) pour suivre une vidéo ou un spectacle lumière
- Plusieurs régisseurs sur un même spectacle (projet partagé sur le réseau)
- **Panneau latéral déplaçable** : un panneau ancré qui peut aussi se placer en haut ou en bas
  de la fenêtre (avec une disposition large et basse de ses onglets) ou flotter dans sa propre
  fenêtre, par exemple sur un second écran. Il faudrait un moyen de le retrouver et de le
  remettre en place, et la position serait gardée d'un lancement à l'autre
- Enregistrement de la sortie programme
- **Panoramique et hauteur animés dans le temps** (une voiture qui passe, un avion, l'effet
  Doppler). Il faudrait un éditeur de courbes dans le temps, qui n'existe pas encore
- Entrées micro en direct, et enregistrement dans un bouton
- Plugins d'effets (LV2, VST3, CLAP)
- Son multicanal (5.1, 7.1)
- Synthèse vocale, pour des annonces provisoires
- Un second ordinateur synchronisé, prêt à prendre le relais
- Pilotage direct de la lumière (Art-Net, DMX)
- Plusieurs écrans, mapping vidéo, NDI
- Chronomètre du spectacle, et photo attachée à un repère
- Comparaison de deux versions d'un projet
- Mode quiz avec buzzers
