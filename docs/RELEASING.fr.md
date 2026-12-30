# Publier une version

[English](RELEASING.md) | Français | [Español](RELEASING.es.md) | [Português (Brasil)](RELEASING.pt.md)

Une version n'est publiée que si les vérifications automatiques et manuelles ci-dessous
réussissent.

## 1. Vérifications automatiques

Sous Linux, avec ce qu'il faut pour [compiler](BUILDING.fr.md) :

```sh
tools/release_tests.sh vX.Y.Z
```

La commande compile à partir de rien, refuse les avertissements du compilateur, lance tous
les tests, vérifie les versions, les traductions, la documentation et le site, puis fait
jouer le programme sur des cartes son virtuelles. Le son de l'ordinateur n'est pas touché.

## 2. Ce que couvrent les scénarios d'utilisateur

Ils pilotent toute la fenêtre à la souris et au clavier, et écoutent ce qui arrive sur la
carte son ([tests/tst_scenarios.cpp](../tests/tst_scenarios.cpp)) :

- construire un spectacle en glissant des fichiers, et le retrouver après un redémarrage ;
- plusieurs sons ensemble, auto mix, lecture tant qu'on appuie, volume général ;
- changer de palette et jouer des jingles permanents pendant qu'un son passe ;
- quitter pendant qu'un son passe ;
- dérouler une pièce avec la conduite, et annuler un GO ;
- le mode spectacle ;
- une liste de sons sur un bouton, une partie répétée libérée par la conduite, un marqueur
  qui lance un repère, la reprise d'une répétition, la conduite en plein écran ;
- la préécoute au casque pendant qu'un son passe ;
- l'arrêt du son à l'antenne par Lecture / Arrêt dans son éditeur ;
- un fichier son absent ;
- chaque changement fait par le menu d'un bouton, puis annuler et rétablir ;
- les effets gardés avec OK et oubliés avec Annuler, l'éditeur de forme d'onde ;
- la grille et les palettes, un son à l'antenne qu'on ne peut pas retirer ;
- une longue séance de modifications faite d'actions au hasard ;
- le chargement des sons en mémoire pendant que des boutons changent ;
- une carte son débranchée puis rebranchée pendant le spectacle ;
- plusieurs sons ajoutés à un bouton, une partie répétée et un marqueur posés dans l'éditeur de
  forme d'onde, puis Annuler, OK, annuler et rétablir ;
- la pré-écoute d'un son à marqueur : rien ne part à l'antenne ;
- des fichiers de 8 à 192 kHz, une liste contenant un fichier abîmé et un fichier absent ;
- une carte son débranchée au milieu d'un fondu enchaîné, et une soirée de gestes au hasard sur
  tous les types de boutons, la carte étant arrachée de temps en temps ;
- une longue série de clics et de touches précipités.

Le contrôleur MIDI a son propre test ([tests/tst_midi.cpp](../tests/tst_midi.cpp)), les cartes
son aussi ([tests/tst_devices.cpp](../tests/tst_devices.cpp)).

## 3. Vérifications manuelles

Aucun test n'entend, ne regarde ni ne clique comme une personne. Avant de publier, vérifier :

- [ ] une vraie carte son : le son est propre, sans claquement ni coupure ;
- [ ] un vrai contrôleur MIDI ;
- [ ] Windows : installateur et version portable, un spectacle joué du début à la fin ;
- [ ] macOS : l'application démarre et joue ;
- [ ] l'AppImage depuis une clé USB ;
- [ ] la fenêtre sur un petit écran et sur un écran haute densité ;
- [ ] les nouveautés de la version, sur chaque système.

## 4. Publier

Écrire `docs/release-notes/vX.Y.Z.md`, relancer les vérifications automatiques avec
l'étiquette, puis pousser celle-ci. GitHub construit chaque paquet, le démarre avec
`--self-test` sur une machine vierge et ne publie la version que si tout réussit.
