<!-- Traduction de 05-palettes-and-hot-jingles.md : garder les deux fichiers à jour dans le même commit. -->

# 5. Palettes et jingles permanents

[English](05-palettes-and-hot-jingles.md) | Français | [Español](05-palettes-and-hot-jingles.es.md) | [Português (Brasil)](05-palettes-and-hot-jingles.pt.md) · [Sommaire](README.fr.md) · Précédent : [Régler un son](04-adjusting-a-sound.fr.md) · Suivant : [Top horaire et flux](06-time-announce-and-streams.fr.md)

## Les palettes

Une palette est une page de boutons, 5 rangées de 6 par défaut. Créez-en autant que nécessaire : une par
émission, par spectacle, par acte ou par scène.

![L'onglet Palettes](images/fr/tab-palettes.png)

L'onglet **Palettes** du panneau latéral les liste :

- Cliquez sur un nom, ou utilisez **▲** / **▼** (touches **Page préc.** / **Page suiv.**),
  pour afficher une palette. Les sons en lecture continuent quand on change de palette.
- **Nouvelle** (touche **E**) crée une palette vide.
- **Renommer** (ou double-clic sur le nom).
- **Dupliquer** en fait une copie, par exemple pour préparer une variante d'un spectacle.
- **Normaliser la palette** amène tous ses sons au même niveau sonore (voir *Régler un
  son*).
- **Supprimer** demande confirmation, et refuse tant qu'un son de la palette joue.

## Les rangées et les colonnes

Chaque palette a de 1 à 12 rangées et de 3 à 10 colonnes, par exemple 4 colonnes sur un
petit écran tactile. Le cadre **Grille** en bas de l'onglet **Palettes** indique la
taille. **+ rangée** et **+ colonne** en ajoutent une en bas ou à droite ; **− rangée** et
**− colonne** suppriment la dernière.

Pour travailler au milieu de la palette, faites un clic droit sur un bouton et utilisez
son sous-menu **Rangée** ou **Colonne** : insérer avant ou après, ou supprimer. Les
rangées ou colonnes suivantes suivent le mouvement, et les boutons gardent leurs réglages.

![Les sous-menus Rangée et Colonne d'un bouton](images/fr/row-menu.png)

Une rangée ou une colonne qui contient des sons n'est jamais supprimée avec eux. Le
programme nomme les boutons en cause (par exemple « La rangée 4 contient 2 sons (boutons
19, 22) ») et propose de les déplacer vers des boutons libres, les plus proches après la
rangée ou la colonne, avant de la supprimer. S'il n'y a pas assez de boutons libres, rien
ne change. La grille ne change pas tant qu'un son de la palette joue.

Les boutons sont numérotés rangée par rangée : insérer ou supprimer une rangée ou une
colonne change le numéro des boutons suivants, ce qui compte pour les assignations MIDI.

## Les jingles permanents

La rangée au-dessus de la palette contient les **jingles permanents** (H1, H2…). Ils
restent à l'écran quelle que soit la palette affichée : indicatif, applaudissements, un
son pour le noir, une musique pour couvrir un incident technique…

Ils fonctionnent comme les autres boutons : glissez-y un fichier, faites un clic droit
pour leur menu. Les réglages permettent d'en afficher une rangée (6 boutons), deux
rangées (12 boutons) ou aucune (voir le [chapitre 8](08-settings.fr.md)).

## Projets

Pour garder tout un spectacle dans un seul fichier et le déplacer sur un autre ordinateur
avec ses sons, voir le [chapitre 12](12-projects.fr.md).

## Sauvegardes et transferts

- **Exporter…** enregistre toutes les palettes et les jingles permanents dans un seul
  fichier JSON : une sauvegarde, ou un moyen de les emporter sur un autre ordinateur.
- **Importer…** ajoute les palettes d'un tel fichier aux vôtres. Il lit aussi les
  fichiers `palette.ini` de Jingle Palette (voir le [chapitre 9](09-coming-from-jingle-palette.fr.md)).

Le fichier exporté contient les chemins des sons, pas les sons eux-mêmes. Sur un autre
ordinateur, gardez les mêmes dossiers, ou réaffectez les boutons marqués
*fichier introuvable*.
