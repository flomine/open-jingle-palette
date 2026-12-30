<!-- Traduction de FEATURES.md : garder les deux fichiers à jour dans le même commit. -->

# Fonctions

[English](FEATURES.md) | Français | [Español](FEATURES.es.md) | [Português (Brasil)](FEATURES.pt.md)

La liste complète de ce que sait faire Open Jingle Palette. Pour ce qui est prévu, voir
la [feuille de route](ROADMAP.fr.md).

## Palettes et boutons

- Palettes de 1 à 12 rangées de boutons (5 rangées de 6 par défaut), autant de palettes
  que nécessaire, changées d'un clic ou avec Page précédente / Page suivante ; ajout,
  insertion et suppression de rangées et
  de colonnes (3 à 10 colonnes) ; une rangée ou colonne
  avec des sons n'est supprimée qu'après les avoir déplacés vers des boutons libres
- **Jingles permanents** : une ou deux rangées de boutons qui restent disponibles quelle
  que soit la palette affichée
- Libellé et couleur personnalisés pour chaque bouton ; choix de la police et de la taille
  des libellés, de l'affichage des numéros de bouton et de la durée des jingles
- Volume de chaque bouton affiché en dB ou en % (réglage global)
- Copier-coller d'un bouton avec tous ses réglages (Ctrl+C / Ctrl+V), aussi entre palettes
  et vers les jingles permanents ; **coller les réglages seuls** (Ctrl+Maj+V) applique le
  volume, les effets et la couleur sans changer le son
- Glisser-déposer de fichiers audio sur les boutons (plusieurs fichiers remplissent les
  boutons libres suivants)
- Déplacement d'un bouton par glisser-déposer avec Maj (échange avec la cible), copie
  avec Ctrl
- Menu du clic droit sur chaque bouton (ou touche Menu) : lire, mettre en pause, affecter
  un fichier, libellé, couleur, volume et effets, point de départ, boucle, mode de
  lecture, jouer après le top horaire, vider

## Lecture

- Démarrage instantané : le début de chaque bouton est gardé prêt en mémoire, le son part
  dès l'appui
- Lit presque tous les formats audio grâce à FFmpeg : MP3, MP2, MP1, OGG/Vorbis, Opus,
  FLAC, WAV, AIFF, M4A/AAC, WMA, modules de tracker et bien d'autres
- **Mixage auto** : lancer un jingle baisse en fondu ceux qui jouent déjà
- **Relance auto** : un appui sur un bouton en lecture le relance au lieu de l'arrêter
- **Lecture maintenue** : le jingle ne joue que tant que le bouton est maintenu
- **Mode de lecture par bouton** : suivre les boutons principaux, nouvel appui pour
  arrêter, nouvel appui pour relancer, ou lecture tant que maintenu
- **Protection contre l'arrêt** : un bouton protégé continue de jouer quand on appuie à
  nouveau dessus ou quand le mixage auto lance un autre jingle
- Boucle, point de départ, point de fin et décalage pour chaque bouton ; pause et reprise
- Vérification avant le spectacle : un bouton contrôle que chaque son existe et se décode, et signale ce qui ne va pas
- Un son qui ne peut pas jouer est signalé dans la barre d'état et le journal ; les autres continuent
- Préchargement : les sons du projet sont décodés en mémoire, plus rien n'est lu sur le disque pendant la lecture
- Reconnexion de la carte son : la lecture reprend quand une carte USB revient
- Reprise après plantage : le spectacle se rouvre tel qu'il était, avec un rapport et un journal des événements
- Annuler / rétablir, et sauvegardes automatiques datées des palettes
- Mode spectacle : verrouille toute modification pendant une représentation ; déverrouillé par appui long ou par code
- Conduite : repères numérotés avec notes et références au texte, joués avec un grand bouton GO (annulable), import / export CSV (tableur)
  (espace), enchaînement automatique, retour / saut / aller à pour les répétitions, tout en
  fondu, export PDF, pilotage MIDI
- Sons liés : des groupes de boutons (même d'autres palettes et des jingles permanents) lancés
  par un seul appui, chacun avec son délai, son volume et son action (arrêt, baisse à un
  niveau, fondu de sortie, relance)
- Atténuation automatique : une voix baisse les autres sons (tous, ceux de sa palette, ou les membres d'un groupe)
  pendant qu'elle joue, avec sa valeur et ses temps de descente et de retour
- Conduite en plein écran : le repère suivant avec sa réplique et les notes en gros caractères (F11)
- Reprise en répétition : repartir de n'importe quel repère, avec les ambiances qui devraient tourner
- Partie répétée à l'intérieur d'un son, un nombre de fois donné ou jusqu'à ce qu'un repère la
  laisse se terminer
- Marqueurs dans un son, qui lancent un repère
- Plusieurs sons sur un bouton : une liste de lecture avec fondu enchaîné au choix, ou un son tiré
  au hasard à chaque appui
- Éditeur de forme d'onde : zoom, curseur de lecture, et repères de début, fin, décalage et fondus à faire glisser
- Curseur de volume sur chaque bouton, verrouillé par défaut (clic droit pour le
  déverrouiller) pour ne pas être déplacé par accident
- Normalisation du niveau sonore (EBU R128) par bouton ou pour toute une palette, mesurée
  en arrière-plan
- Les sons continuent de jouer quand on affiche une autre palette

## Effets

Réglés bouton par bouton et entendus en direct pendant le réglage :

- Volume
- Égaliseur graphique 7 bandes (63 Hz à 16 kHz, ±12 dB)
- Distorsion et bit crusher (vieille radio, haut-parleur abîmé, voix de robot)
- Compresseur et limiteur, pour égaliser le niveau d'un jingle parlé ou d'une ambiance
- Filtres passe-haut et passe-bas (24 dB par octave, fréquence réglable)
- Réverbération (dosage, taille de la pièce, amortissement) et écho (dosage, durée, répétitions)
- Préréglages d'effets : téléphone, derrière une porte, mégaphone, cathédrale, petite pièce
- Lecture à l'envers (fichiers de 3 minutes au plus)
- Boucle sans coupure : la fin d'un son en boucle est enchaînée à son début
- Variation aléatoire de la hauteur et du volume à chaque lecture
- Panoramique (gauche / droite) et largeur stéréo, jusqu'au mono
- Fondu d'entrée et de sortie pour chaque bouton (jusqu'à 30 s), de forme linéaire, logarithmique ou en S
- Changements de tempo, de hauteur et de vitesse de lecture ; les comptes à rebours
  indiquent le temps réel restant

## Projets

- **Tout sur une clé USB** : avec un dossier `openjp-data` à côté du programme, les réglages,
  les palettes et les sauvegardes restent sur la clé, partagés par la version portable
  Windows et l'AppImage Linux
- Un **fichier de projet** (`.ojp`) garde tout un spectacle : palettes, jingles permanents,
  modes de lecture et dossier des sons
- Le **dossier des sons** d'un projet rend les chemins de ses sons relatifs : le projet se
  déplace sur un autre ordinateur ou un autre système avec ses sons
- Liste des projets récents ; le dernier projet se rouvre au démarrage
- **Rassembler les sons** : copie tous les sons du projet dans un dossier `Sounds` à côté du
  fichier de projet, pour emporter un spectacle complet dans un seul dossier
- Fenêtre **Sons manquants** : liste les sons introuvables et les relocalise en cherchant
  dans un dossier (par nom, puis par taille et empreinte du contenu) ou en désignant un
  fichier, ce qui relocalise aussi les autres sons du même dossier déplacé
- Les palettes actuelles peuvent être enregistrées comme premier projet à tout moment

## Fonctions

- Chaque partie du programme peut être masquée dans l'onglet Fonctions des réglages (conduite, sons liés, flux, annonce de l'heure, jingles permanents, sorties, fenêtre de volume et d'effets, MIDI, mode spectacle), avec ses touches et ses actions MIDI ; rien n'est supprimé et ce qu'une partie masquée contient est conservé ; ses options sont grisées
- Au premier démarrage, une question : tout afficher, ou choisir les fonctions

## Affichage

- Grand compte à rebours à sept segments du jingle à l'antenne, avec alerte de fin réglable, barre d'avancement, temps écoulé et durée totale, et nombre de sons à l'antenne
- Le repère que GO lancerait ensuite, affiché sur l'afficheur
- Barres de spectre animées (24 bandes, du vert au rouge, avec des repères de crête qui retombent), désactivables
- Heure, date et numéro de semaine, aux formats réglables
- VU-mètre stéréo
- Thème sombre pensé pour les studios et les régies dans la pénombre, et thème clair pour les pièces lumineuses
- Indicateurs des boutons en lettres ou en icônes, lisibles sur toutes les couleurs de bouton
- Boutons en relief (dégradé, liseré clair, ombre), avec option pour revenir au plat
- Un fichier journal pour les rapports de bogue (version, système, périphériques, problèmes), avec un mode détaillé facultatif et un bouton pour copier les informations de diagnostic
- Panneau latéral à droite ou à gauche de la fenêtre, au choix

## Top horaire et flux

- **Top horaire** : joue un signal horaire (six bips intégrés ou n'importe quel son) à la
  minute et à la seconde choisies, suivi éventuellement d'un jingle, une fois ou toutes
  les heures ; peut d'abord baisser le flux réseau en fondu
- Lecture de webradios et de flux réseau (HTTP, HTTPS, Icecast, Shoutcast…)

## Sorties audio

- Choix du périphérique de sortie ; fonctionne même sans carte son
- **Sortie auxiliaire** : une copie des jingles sur un second périphérique, avec son
  propre niveau et sans dépendre du volume principal, par exemple pour alimenter un
  encodeur de diffusion par un câble audio virtuel
- **Plusieurs sorties** : jusqu'à sept sorties en plus de la principale, chacune sur une paire de
  canaux de n'importe quelle carte son ; un bouton, un groupe ou un repère choisit celles où il
  joue
- **Pré-écoute** au casque : un bouton, ou les fenêtres de forme d'onde et d'effets, écoutés sans
  rien envoyer à l'antenne
- Vumètre, volume, limiteur et retard (pour aligner les sorties) pour chaque sortie
- Si une carte son disparaît, ses sons vont à la sortie principale ou à une carte de secours, et
  reviennent avec elle

## Pilotage

- **Musique ⏯** : met en pause et relance le lecteur de musique de l'ordinateur (Linux et Windows)
- Raccourcis clavier (ci-dessous)
- **Pilotage MIDI** : lancer les boutons et les jingles permanents, tout arrêter, changer
  de palette ou activer les modes depuis un clavier MIDI, des pads ou une console, réglé
  par apprentissage ; les pads maintenus fonctionnent avec la lecture maintenue, et les
  changements de programme peuvent choisir la palette

### Raccourcis clavier

| Touche                        | Action                                                       |
|-------------------------------|--------------------------------------------------------------|
| Espace / Entrée               | Appuyer sur le bouton sélectionné (Tab passe d'un bouton à l'autre) |
| Espace (modifiable)           | GO, quand il y a une conduite                          |
| Retour arrière (modifiable)   | Annuler le dernier GO                                  |
| Échap                         | Arrêter tous les jingles                                     |
| M                             | Mixage auto marche/arrêt                                     |
| R                             | Relance auto marche/arrêt                                    |
| H                             | Lecture maintenue marche/arrêt                               |
| A                             | Mode affectation : cliquer sur un bouton pour choisir son fichier |
| P                             | Pré-écoute marche/arrêt : les boutons jouent au casque       |
| E                             | Nouvelle palette                                             |
| N                             | Top horaire marche/arrêt                                     |
| C                             | Choisir le jingle joué après le signal horaire               |
| L                             | Aller à l'adresse du flux                                    |
| Page préc. / Page suiv.       | Palette précédente / suivante                                |
| F11                           | Conduite en plein écran, oui / non                           |

## Fichiers et réglages

- Importation des fichiers `palette.ini` de Jingle Palette, avec conversion automatique
  des chemins Windows et recherche des fichiers déplacés
- Exportation et importation de toutes les palettes dans une sauvegarde JSON
- Palettes enregistrées automatiquement et de façon sûre après chaque modification
- Recherche d'une nouvelle version depuis la fenêtre « À propos », ou au démarrage si
  l'option est activée
- Interface en français, anglais, italien, espagnol, allemand, grec, hongrois et portugais du Brésil
- Fonctionne sous Linux et Windows ; une version **bêta** pour macOS (Apple silicon) est aussi
  compilée, et des testeurs sont recherchés
