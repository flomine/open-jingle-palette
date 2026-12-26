<!-- Traduction de 12-projects.md : garder les deux fichiers à jour dans le même commit. -->

# 12. Les projets

[English](12-projects.md) | Français | [Español](12-projects.es.md) | [Português (Brasil)](12-projects.pt.md) · [Sommaire](README.fr.md) · Précédent : [Dépannage](11-troubleshooting.fr.md) · Suivant : [Les sons liés](13-linked-sounds.fr.md)

Un projet garde tout un spectacle dans un seul fichier : ses palettes, ses jingles
permanents, le dossier de ses sons et quelques réglages. On peut avoir un projet par
émission, par pièce ou par tournée, et déplacer un projet sur un autre ordinateur avec
ses sons.

## L'onglet Projet

L'onglet **Projet** du panneau latéral indique le projet ouvert et propose les
commandes :

- **Nouveau…** crée un projet vide dans le fichier de votre choix. Le dossier de ce
  fichier devient le dossier des sons du projet.
- **Ouvrir…** ouvre un fichier de projet (`.ojp`). Les projets récents sont listés en
  dessous ; un double-clic en ouvre un.
- **Enregistrer sous…** garde dans un fichier de projet les palettes que vous voyez.
  C'est ainsi qu'on transforme ses palettes actuelles en un premier projet : rien n'est
  perdu, et les palettes par défaut restent comme elles étaient.
- **Fermer** revient aux palettes par défaut, celles d'avant les projets.

Le programme rouvre le projet qui était ouvert la dernière fois. Chaque modification
est enregistrée dans le fichier du projet au fil de l'eau, comme pour les palettes par
défaut. On ne peut pas ouvrir, créer ou fermer un projet tant qu'un son joue.

## Le dossier des sons

Le **dossier des sons** d'un projet est le dossier où vivent ses sons. Les sons qui s'y
trouvent sont enregistrés avec un chemin relatif à ce dossier, et le dossier lui-même est
enregistré relativement au fichier du projet. Si vous copiez tout le dossier (fichier du
projet et sons) sur une clé USB ou sur un autre ordinateur, même sous un autre système,
le projet retrouve ses sons.

Les sons hors du dossier des sons gardent leur chemin complet, comme les flux web.
Choisissez un autre dossier avec **Choisir…**, ou **Aucun** pour enregistrer tous les
chemins en entier.

## Les sons manquants

Quand un fichier son a été déplacé, renommé ou supprimé, son bouton affiche une erreur. Le
bouton **Sons manquants…** de l'onglet Projet liste chaque son introuvable, une seule
fois, avec les boutons qui l'utilisent. Le programme vous prévient aussi quand vous
ouvrez un projet dont des sons manquent.

- **Chercher dans un dossier…** cherche les sons dans un dossier et ses sous-dossiers. Il
  compare d'abord le nom du fichier (sans tenir compte des majuscules, donc cela marche
  aussi pour un projet venu de Windows). Si plusieurs fichiers portent le même nom, il
  garde celui qui a la même taille et le même contenu que l'original, grâce à l'empreinte
  enregistrée avec le projet. Si un fichier a été renommé, il le retrouve par sa taille et
  son contenu.
- **Désigner…** (ou un double-clic sur une ligne) permet de choisir le fichier d'un son. Si
  le fichier porte le même nom, le programme considère que tout le dossier a bougé et
  relocalise les autres sons qui s'y trouvaient, du moment qu'ils y sont.

Si plusieurs fichiers portent le même nom et que rien ne permet de les distinguer, le
programme ne devine pas : utilisez **Désigner…**. Rien ne change avant de cliquer sur
**Relocaliser**.

## Rassembler les sons

Pour emporter un spectacle complet dans un seul dossier, utilisez **Rassembler les sons…**
dans l'onglet Projet. Le projet doit d'abord avoir été enregistré. Le programme copie
chaque fichier son utilisé par le projet dans un dossier **Sounds** à côté du fichier de
projet, puis fait de ce dossier le dossier des sons du projet. Ensuite, le dossier du
projet seul (le fichier `.ojp` et `Sounds`) est tout le spectacle : copiez-le sur une clé
USB ou un autre ordinateur et ouvrez-le.

- Chaque fichier est copié une seule fois, même si plusieurs boutons l'utilisent. Deux
  fichiers différents de même nom reçoivent « (2) », « (3) »… dans la copie.
- Un son déjà présent dans le dossier **Sounds**, ou qui y a une copie identique, n'est pas
  recopié.
- Les fichiers d'origine ne sont pas touchés, et rien n'est écrasé.
- Le programme affiche la taille à copier avant de commencer, vérifie la place libre, et
  peut être annulé ; dans ce cas, ou si un fichier ne peut pas être copié, le projet reste
  inchangé.
- Les sons introuvables restent tels quels (voir *Les sons manquants* plus haut) ; les
  flux web ne sont pas copiés.

Les sons du top horaire (le signal et le jingle joué après) sont des réglages du programme
et non du projet : ils ne sont pas rassemblés.

## Tout sur une clé USB

À partir de la version 1.8, le programme peut garder ses réglages sur une clé au lieu de
l'ordinateur, et la version portable Windows et l'AppImage Linux les partagent alors. Créez
un dossier vide nommé **`openjp-data`** à côté des programmes :

```
Clé USB
├── openjp-data/            les réglages, communs aux deux
├── Windows/
│   └── OpenJinglePalette/  la version portable dézippée (openjp.exe)
├── Linux/
│   └── OpenJinglePalette-….AppImage
└── MonSpectacle/
    ├── MonSpectacle.ojp
    └── Sounds/
```

Le programme cherche ce dossier à côté de lui et jusqu'à deux dossiers au-dessus. S'il le
trouve, les réglages, les palettes par défaut, les sauvegardes automatiques et les journaux
y sont enregistrés. Sinon, tout reste sur l'ordinateur, comme avant. Pour vérifier que le
dossier est bien pris en compte, ouvrez **Réglages**, onglet **Affichage** : il indique
**Réglages enregistrés dans :** suivi du dossier.

- La première fois, le dossier reçoit les réglages et les palettes par défaut de
  l'ordinateur utilisé, qui restent tels quels.
- Les fichiers présents sur la clé sont repérés par rapport à elle : la lettre du lecteur
  n'a pas d'importance.
- Les sorties audio et l'appareil MIDI sont mémorisés pour chaque système, car leurs noms
  diffèrent : choisissez-les une fois sous Windows et une fois sous Linux.
- Les sons présents seulement sur un ordinateur ne suivent pas : utilisez un projet et
  **Rassembler les sons…**.
- Prenez une clé formatée en exFAT et éjectez-la proprement. Si Linux refuse de lancer
  l'AppImage depuis la clé, copiez-la sur l'ordinateur avec le dossier `openjp-data`, puis
  recopiez ce dossier sur la clé quand vous avez terminé.

## Ce que contient un projet

- toutes les palettes, avec la taille de leur grille, et les jingles permanents ;
- les réglages des boutons : son, libellé, couleur, volume, effets, positions, mode de
  lecture ;
- la palette affichée, **Mixage auto**, **Relance auto**, **Lecture maintenue** et le
  nombre de rangées de jingles permanents.

Le programme enregistre aussi la taille et une empreinte de chaque fichier son quand il
sauvegarde le projet. L'empreinte ne change pas si le fichier est copié ou renommé ; elle
sert à retrouver un son qui a bougé.
