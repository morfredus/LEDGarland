# LEDGarland

**Version 5.10.0** · Firmware ESP32 (PlatformIO / Arduino) · [English version](README.md)

Contrôleur pour une **guirlande LED bi-directionnelle à 2 fils** (driver TB6612FNG) et une **matrice NeoPixel 8x8**, avec tableau de bord web, mises à jour OTA, modes déclenchés par détection de mouvement et écran OLED optionnel.

| | |
|---|---|
| **Cartes** | ESP32 Classic (DevKitC / IdeaSpark), ESP32 Wroom (DevKit V1), ESP32-S3 Mini, ESP32-S3 Super Mini |
| **Guirlande** | 9 effets + Off + Auto, PWM 8 bits à 5 kHz |
| **Matrice** | 39 animations intégrées en 4 thèmes (Noël, Fête, Pâques, Moderne), jouées toutes ensemble ou par thème ; **éditeur web pour vos propres animations** (pixel par pixel, couleurs, images, enregistrer/modifier/supprimer) ; luminosité 0-255 |
| **Commande** | Interface web, 2 boutons physiques, nom mDNS (`garland.local` par défaut) |
| **Capteurs** | PIR HC-SR501 ou radar RCWL-0516, détection automatique |
| **Persistance** | Réglages sauvegardés en NVS et restaurés au démarrage |

## Sommaire

1. [Démarrage rapide](#démarrage-rapide)
2. [Utilisation](#utilisation)
3. [Configuration](#configuration)
4. [Organisation du projet](#organisation-du-projet)
5. [Développement](#développement)
6. [Documentation](#documentation)

## Démarrage rapide

1. **Installer** [PlatformIO](https://platformio.org/) (extension VS Code ou CLI).
2. **Wi-Fi** : copier `include/secrets_example.h` vers `include/secrets.h` et y lister vos réseaux (fichier ignoré par git ; le réseau connu le plus fort est utilisé).
3. **Câbler** les composants : voir [docs/PIN_MAPPING_FR.md](docs/PIN_MAPPING_FR.md) et [docs/HARDWARE_GUIDE_FR.md](docs/HARDWARE_GUIDE_FR.md). Découplage de l'alimentation de la matrice : [docs/POWER_DECOUPLING_FR.md](docs/POWER_DECOUPLING_FR.md).
4. **Compiler et téléverser** l'environnement correspondant à votre carte :

   | Carte | Environnement |
   |---|---|
   | ESP32 Classic (DevKitC) | `esp32devkitc` |
   | ESP32 Wroom (DevKit V1) | `esp32wroom` |
   | ESP32-S3 Mini / Super Mini | `esp32s3_supermini` (défaut ; `esp32s3_mini` est un alias) |

   ```bash
   pio run -e esp32s3_supermini -t upload
   pio device monitor
   ```
5. **Ouvrir** `http://garland.local` (ou l'IP affichée sur l'OLED / le moniteur série).

> **Définitions de cartes** : `boards/` contient les cartes S3 et `platformio.ini` le désigne via `boards_dir`. Si la variable d'environnement `PLATFORMIO_BOARDS_DIR` est définie, elle prend le dessus : copiez alors les JSON dans le dossier qu'elle indique.

## Utilisation

### Commandes physiques

| Commande | Action |
|---|---|
| **Bouton utilisateur**, 1 clic | Animation de guirlande suivante |
| **Bouton utilisateur**, 2 clics | Animation de matrice suivante |
| **Bouton utilisateur**, appui long | Mode de fonctionnement suivant |
| **Bouton BOOT**, appui long (1 s) | Redémarrage |

### Modes de fonctionnement

| Mode | Guirlande | Matrice |
|---|---|---|
| **Permanent** | toujours allumée | toujours allumée |
| **Détection (tout)** | allumée après un mouvement, pendant la durée réglée | suit la guirlande |
| **Détection (guirlande)** | allumée après un mouvement | toujours allumée |

Au démarrage, une animation d'intro de 10 secondes est jouée, puis le mode et l'animation sauvegardés sont appliqués. En animation **Auto**, la guirlande et la matrice parcourent chacune leurs animations à leur propre intervalle (5 s à 5 min).

### Écran OLED

SSD1306 optionnel, 128x64 (ou 128x32 via `OLED_HEIGHT`). Trois modes, réglables depuis l'interface web et sauvegardés : **Animé** (état + animation décorative), **Statique**, **Éteint**. Il affiche le réseau Wi-Fi, l'IP, le nom `.local`, le mode et les animations en cours.

### Tableau de bord web

Ouvrez l'adresse de l'appareil dans un navigateur : informations système, commandes de la guirlande et de la matrice (sauvegarde instantanée, sans bouton « Appliquer »), intervalles, luminosité de la matrice, mode d'affichage, nom d'appareil (mDNS) et mise à jour du firmware. L'état complet en JSON est disponible sur `/status` ; la liste des routes est dans [docs/ARCHITECTURE_FR.md](docs/ARCHITECTURE_FR.md#api-web).

### Mises à jour OTA

- **Navigateur** : `http://garland.local/update`, puis choisir `firmware.bin`.
- **PlatformIO** : `pio run -e <env> -t upload --upload-port <IP de l'appareil>`.

Voir [docs/OTA_UPDATE_FR.md](docs/OTA_UPDATE_FR.md).

> **Sécurité** : l'interface web et les deux modes OTA n'ont **aucune authentification**. N'utilisez l'appareil que sur un réseau privé de confiance. Les routes qui modifient l'état (`/reboot`, `/save`, `/load`, `/erase`) exigent `POST`.

## morfSystem

LEDGarland s'annonce sur le réseau local au parc [morfSystem](https://github.com/morfredus) : un court heartbeat UDP (`morfbeacon/1`, port 45454, toutes les 15 s) déclarant la capacité `web_ui`, pour qu'un moniteur puisse lister l'appareil et lier son interface. Le détail est lu à la demande sur `GET /status` (version, état, mémoire libre, API offerte) et `GET /healthz` répond 200 quand l'appareil est vivant.

L'appareil reste entièrement autonome : sans récepteur sur le réseau rien ne change, et `-D MORF_ECOSYSTEM_ENABLED=0` coupe l'annonce (par exemple sur un banc de test). L'émetteur est une copie vendorée non modifiée dans `third_party/morf/beacon-arduino/` (voir son README).

## Configuration

| Quoi | Où |
|---|---|
| Réseaux Wi-Fi | `include/secrets.h` |
| Nom d'appareil par défaut, intervalles d'animation, taille/rotation OLED, mode d'affichage par défaut | `include/config.h` |
| Brochage par carte | `include/board_config.h` |
| Logs de debug série | `-D ENABLE_DEBUG_LOG` dans `platformio.ini` (à retirer pour une build silencieuse) |
| Annonce morfSystem | `MORF_ECOSYSTEM_ENABLED` dans `config.h` (1 par défaut) |
| Version du projet | `PROJECT_VERSION` dans `platformio.ini` (source unique) |

Tout ce qui est modifié à l'exécution (mode, animations, intervalles, luminosité, nom d'appareil, mode d'affichage) est stocké en flash (NVS) et restauré au démarrage. `/erase` efface tout.

## Organisation du projet

```
include/          En-têtes publics (un par module) + board_config.h, config.h
src/
  main.cpp                    Assemble les modules : setup(), loop(), boutons
  garland_control.cpp         Animations de guirlande, modes, capteur de mouvement
  matrix8x8_control.cpp       État de la matrice, mode auto, persistance
  matrix8x8_animations.cpp    Une fonction de rendu par animation de matrice
  matrix8x8_internal.h        Interface privée entre les deux fichiers matrice
  matrix_custom.cpp           Animations perso : stockage LittleFS, validation, lecture
  morf_presence.cpp           morfSystem : heartbeat morfBeacon, document /status
  device_settings.cpp         Nom d'appareil et mode d'affichage (NVS)
  network_manager.cpp         Wi-Fi (multi-réseaux), mDNS, ArduinoOTA
  web_interface.cpp           Routes HTTP et OTA web
  web_pages.cpp               Génération du HTML
  display_oled.cpp            Pilote OLED (U8g2)
  display_presenter.cpp       Compose l'état affiché sur l'OLED
include/nvs_store.h           Enveloppe RAII de l'API NVS
boards/                       Définitions de cartes PlatformIO
docs/                         Guides (EN + FR)
```

Responsabilités des modules et flux de données : [docs/ARCHITECTURE_FR.md](docs/ARCHITECTURE_FR.md).

## Développement

```bash
pio run                      # compile l'environnement par défaut
pio run -e esp32wroom        # compile un autre environnement
```

Une GitHub Action compile tous les environnements à chaque push. Conventions :

- C++17 standard : `constexpr` plutôt que `#define` pour les constantes, espaces de noms anonymes / `static` pour le code privé à un fichier, `nullptr`, RAII (`NvsStore`).
- Un module = un en-tête + un source, une seule responsabilité ; les modules ne communiquent que par leurs en-têtes.
- Ne jamais bloquer dans `loop()` : utiliser des minuteries `millis()`.
- Commentaires de type Doxygen (`/** ... */`) sur toute fonction publique.

Ajouter une animation de matrice : voir [docs/ARCHITECTURE_FR.md](docs/ARCHITECTURE_FR.md#ajouter-une-animation).

## Documentation

[Guide utilisateur](docs/USER_GUIDE_FR.md) · [Animations matrice et éditeur](docs/MATRIX_ANIMATIONS_FR.md) · [Architecture](docs/ARCHITECTURE_FR.md) · [Brochage](docs/PIN_MAPPING_FR.md) · [Matériel](docs/HARDWARE_GUIDE_FR.md) · [Capteur PIR](docs/PIR_SENSOR_SETUP_FR.md) · [Capteur radar](docs/RADAR_SENSOR_SETUP_FR.md) · [OTA](docs/OTA_UPDATE_FR.md) · [Dépannage](docs/TROUBLESHOOTING_FR.md) · [Changelog](CHANGELOG_FR.md)

Chaque guide existe aussi en anglais (sans suffixe `_FR`).

## Licence

Fourni tel quel, pour un usage personnel et pédagogique. Merci à PlatformIO, Adafruit (NeoPixel) et aux auteurs de U8g2, ArduinoJson et OneButton.
