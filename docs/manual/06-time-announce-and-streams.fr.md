<!-- Traduction de 06-time-announce-and-streams.md : garder les deux fichiers à jour dans le même commit. -->

# 6. Top horaire et flux

[English](06-time-announce-and-streams.md) | Français | [Español](06-time-announce-and-streams.es.md) | [Português (Brasil)](06-time-announce-and-streams.pt.md) · [Sommaire](README.fr.md) · Précédent : [Palettes et jingles permanents](05-palettes-and-hot-jingles.fr.md) · Suivant : [Pilotage MIDI](07-midi.fr.md)

> Les onglets **Heure** et **Flux** peuvent être masqués : s'il en manque un, recochez-le dans **Réglages → Fonctions** (voir le [chapitre 8](08-settings.fr.md)).

## Le top horaire

Le top horaire joue un signal à un moment précis, par exemple les six bips avant le
journal de l'heure pile, suivis éventuellement d'un jingle.

![L'onglet Heure](images/fr/tab-time.png)

Dans l'onglet **Heure** :

1. **Top à minute:seconde** : le moment où le signal part, chaque heure. Avec les bips
   intégrés, gardez *59:55* : le bip long tombe exactement à l'heure pile.
2. **Signal horaire** : **Intégré** (six bips) ou **Choisir…** n'importe quel son.
3. **Jingle après le signal** (facultatif) : cliquez sur **Choisir un bouton** (touche
   **C**), puis sur le bouton du jingle. **Aucun** le retire. **Délai du jingle** indique
   combien de secondes après le début du signal il démarre.
4. **Répéter toutes les heures** : sinon, le top ne joue qu'une fois.
5. **Baisser le flux en fondu** : baisse le flux réseau quand le signal démarre.

Cliquez ensuite sur **Top horaire** (touche **N**) : le bouton passe au bleu et indique
*Prêt pour* l'heure du prochain signal. L'afficheur l'indique aussi. Cliquez à nouveau
pour annuler.

Si l'ordinateur était en veille à l'heure prévue, le signal n'est pas joué en retard :
le programme attend l'heure suivante.

## Les flux réseau

L'onglet **Flux** joue une webradio ou n'importe quel flux audio (HTTP, HTTPS, Icecast,
Shoutcast…).

![L'onglet Flux](images/fr/tab-stream.png)

Tapez ou collez l'adresse (la touche **L** amène dans le champ) et cliquez sur **Lire le
flux**. L'état affiché en dessous indique *Connexion…*, *Lecture en cours* ou la raison
d'un échec. Les dernières adresses utilisées restent dans la liste.

**Tout arrêter** n'arrête pas le flux, et le mixage auto ne le baisse pas : il est fait
pour tourner en arrière-plan, par exemple pour relayer une émission entre vos propres
jingles.
