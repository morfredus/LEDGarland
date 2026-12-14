# Animations de la matrice : analyse et éditeur perso

## 1. Analyse des animations intégrées

Les 39 animations intégrées sont écrites en fonctions C++ (`matrix8x8_animations.cpp`). Leur lecture fait apparaître trois familles :

| Famille | Nombre | Exemples | Fonctionnement |
|---|---|---|---|
| **Images avec un mouvement simple** | environ 15 | Tree, Heart, Easter Egg, Chick, Reindeer, Gingerbread, Wreath, Bell, Gift, Presents, Bunny, Candy Cane, Santa, Stocking, Star | Un bitmap ou quelques formes dessinées, plus une pulsation de couleur ou un clignotement |
| **Générateurs** | environ 20 | Snow, Meteor, Confetti, Plasma, Matrix Rain, Campfire, Radar, Fireworks, Rainbow Wave, Disco Ball | Aléatoire, physique (particules, propagation de chaleur) ou maths (sinus, teinte) calculés en direct ; jamais deux fois pareil |
| **Horloge / compteurs** | 2 | Clock, Countdown | Dépendent de l'heure |

**Conclusion.** Écrire chaque animation en code est le bon outil pour les *générateurs*, qu'on ne peut pas remplacer par des données. Pour les *images avec un mouvement simple*, le code est mal adapté : changer un pixel ou une couleur oblige à modifier le C++, recompiler et reflasher.

**Décision : un modèle hybride.**

- Les animations intégrées restent du code (inchangées, sauvegardées dans `backup/animations-v5.8.0/` et dans le tag git `v5.8.0`).
- Les nouvelles animations « images » sont des **données**, créées dans l'éditeur web (`/matrix`), stockées dans la flash de l'appareil, modifiables à tout moment sans recompiler.
- Les deux types cohabitent : une animation perso se joue seule, s'enchaîne avec le thème *Perso*, ou s'atteint avec le bouton physique.

La conversion des « images » intégrées en données n'a volontairement **pas** été faite : leurs pulsations de couleur devraient être redessinées en autant d'images, et le résultat ne serait pas identique. Elle reste possible une par une, plus tard.

## 2. L'éditeur (`/matrix`, onglet « Éditeur de matrice »)

- **Grille 8x8** : clic ou glissé pour peindre ; outils : crayon, gomme, remplissage, vider.
- **Palette** : jusqu'à 16 couleurs ; la première est « éteint ». Modifiez la couleur choisie avec le sélecteur de couleur, ajoutez-en avec *+ Couleur*.
- **Images** : jusqu'à 32 par animation. Ajouter une image vide, dupliquer, supprimer, réordonner (◀ ▶), régler la durée de chaque image (40 ms à 10 s) ou appliquer une même durée à toutes.
- **Aperçu en direct** dans la page, à la vitesse réelle.
- **Affichage en direct sur la matrice** : tant que l'éditeur est ouvert, l'image que vous éditez s'affiche sur la matrice physique au fur et à mesure du dessin (case *Afficher en direct sur la matrice*, cochée par défaut). Il prend le pas sur toute animation, même matrice éteinte, et s'arrête tout seul 4 secondes après la fermeture de l'éditeur. Lancer une animation avec *Jouer* le désactive pour qu'elle soit visible ; recochez la case pour le réactiver.
- **Enregistrer**, *Enregistrer et jouer sur la matrice*, *Enregistrer une copie*, **Supprimer**. Jusqu'à 16 animations perso, conservées après redémarrage et mise à jour du firmware.

Sur le tableau de bord, la carte matrice liste **Mes animations** : un clic joue l'animation. Dans le sélecteur de **thème**, *Perso* fait parcourir uniquement vos animations par le mode Auto. Avec le bouton physique, les animations perso suivent les animations intégrées.

## 3. Format de fichier

Stocké dans LittleFS sous `/anims/<id>.json` (id de 0 à 15) :

```json
{"name":"Coeur","palette":["#000000","#ff0000"],
 "frames":[{"ms":400,"px":"0000000001100110..."},{"ms":400,"px":"..."}]}
```

`px` contient exactement 64 caractères hexadécimaux : l'index de palette de chaque pixel, ligne par ligne de haut en bas. Le firmware valide tout à l'enregistrement (nom de 1 à 20 caractères, 2 à 16 couleurs `#rrggbb`, 1 à 32 images, durées de 40 à 10000 ms, pixels dans la palette, 6 Ko maximum) et refuse un fichier invalide avec un message lisible.

Vous pouvez éditer ces fichiers à la main via l'API (`GET /api/anim?id=N`, `POST /api/anim?id=N`) si vous préférez le texte.

## 4. Notes techniques

- Affichage en direct : la page envoie l'image courante (`POST /api/preview`, palette + 64 pixels) à chaque changement, une requête à la fois, puis toutes les 1,5 s pour maintenir l'aperçu ; l'appareil l'abandonne après 4 s sans nouvelle (`CUSTOM_PREVIEW_TIMEOUT_MS`) et `/api/preview_stop` l'arrête tout de suite. Rien n'est enregistré.
- Module `matrix_custom.cpp` : stockage, validation, et `animateCustom()` qui dessine l'image courante et avance selon la durée. Une seule animation est chargée en RAM à la fois (environ 2,3 Ko).
- `MATRIX_ANIM_CUSTOM` est placé **après** `MATRIX_ANIM_AUTO` dans l'enum pour que les ids sauvegardés par les versions précédentes restent valides.
- Flash : la partition `spiffs` (1,4 Mo avec `default.csv`) est utilisée via LittleFS ; `board_build.filesystem = littlefs` est défini dans `platformio.ini`. Une mise à jour du firmware (OTA ou USB) ne l'efface pas. Un *erase flash* l'efface.
- Comme le reste de l'interface web, l'API de l'éditeur n'a **aucune authentification**.
