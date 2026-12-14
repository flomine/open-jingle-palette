<!-- Traduction de 05-palettes-and-hot-jingles.md : garder les deux fichiers à jour dans le même commit. -->

# 5. Palettes et jingles permanents

[English](05-palettes-and-hot-jingles.md) | Français · [Sommaire](README.fr.md) · Précédent : [Régler un son](04-adjusting-a-sound.fr.md) · Suivant : [Top horaire et flux](06-time-announce-and-streams.fr.md)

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
- **Supprimer** demande confirmation, et refuse tant qu'un son de la palette joue.

## Les rangées

Chaque palette a de 1 à 12 rangées. Le cadre **Grille** en bas de l'onglet **Palettes**
indique la taille et propose **+ rangée**, qui ajoute une rangée en bas, et **− rangée**,
qui supprime la dernière.

Pour travailler au milieu de la palette, faites un clic droit sur un bouton et utilisez
son sous-menu **Rangée** : **Insérer une rangée au-dessus**, **Insérer une rangée en
dessous** ou **Supprimer cette rangée**. Les rangées suivantes suivent le mouvement, et
les boutons gardent leurs réglages.

Une rangée qui contient au moins un son n'est jamais supprimée : le programme nomme les
boutons en cause (par exemple « La rangée 4 ne peut pas être supprimée : 2 boutons sont
affectés (19, 22) »). Videz-les d'abord. La grille ne change pas tant qu'un son de la
palette joue.

## Les jingles permanents

La rangée au-dessus de la palette contient les **jingles permanents** (H1, H2…). Ils
restent à l'écran quelle que soit la palette affichée : indicatif, applaudissements, un
son pour le noir, une musique pour couvrir un incident technique…

Ils fonctionnent comme les autres boutons : glissez-y un fichier, faites un clic droit
pour leur menu. Les réglages permettent d'en afficher une rangée (6 boutons), deux
rangées (12 boutons) ou aucune (voir le [chapitre 8](08-settings.fr.md)).

## Sauvegardes et transferts

- **Exporter…** enregistre toutes les palettes et les jingles permanents dans un seul
  fichier JSON : une sauvegarde, ou un moyen de les emporter sur un autre ordinateur.
- **Importer…** ajoute les palettes d'un tel fichier aux vôtres. Il lit aussi les
  fichiers `palette.ini` de Jingle Palette (voir le [chapitre 9](09-coming-from-jingle-palette.fr.md)).

Le fichier exporté contient les chemins des sons, pas les sons eux-mêmes. Sur un autre
ordinateur, gardez les mêmes dossiers, ou réaffectez les boutons marqués
*fichier introuvable*.
