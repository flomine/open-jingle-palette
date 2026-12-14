<!-- Traduction de 12-projects.md : garder les deux fichiers à jour dans le même commit. -->

# 12. Les projets

[English](12-projects.md) | Français · [Sommaire](README.fr.md) · Précédent : [Dépannage](11-troubleshooting.fr.md)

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

## Ce que contient un projet

- toutes les palettes, avec la taille de leur grille, et les jingles permanents ;
- les réglages des boutons : son, libellé, couleur, volume, effets, positions, mode de
  lecture ;
- la palette affichée, **Mixage auto**, **Relance auto**, **Lecture maintenue** et le
  nombre de rangées de jingles permanents.

Le programme enregistre aussi la taille et une empreinte de chaque fichier son quand il
sauvegarde le projet. L'empreinte ne change pas si le fichier est copié ou renommé ; elle
sert à retrouver un son qui a bougé.
