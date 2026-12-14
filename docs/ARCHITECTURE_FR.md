# Architecture (v5.10.0)

## Principes

- **Un module, une responsabilité.** Chaque module a un en-tête (API publique, commentaires Doxygen) et un fichier source ; les modules ne communiquent que par leurs en-têtes.
- **Aucun code bloquant dans `loop()`.** Tout est cadencé par `millis()`. Les seuls `delay()` sont au démarrage et juste avant un redémarrage.
- **C++17 standard.** Constantes `constexpr`, espaces de noms anonymes pour le code privé, RAII pour les ressources (`NvsStore`), tables plutôt que `switch` répétés.
- **Sources de vérité uniques.** Version dans `platformio.ini` ; valeurs par défaut dans `config.h` ; broches dans `board_config.h`.

## Modules

```
                         main.cpp  (setup / loop / boutons)
     ┌──────────────┬───────────┴───────────┬─────────────────┐
garland_control  matrix8x8_control   network_manager   display_presenter
                    │   └ matrix8x8_animations    │         │
                    │                       web_interface   display_oled
                    └──────────┬───────────────────┘
               device_settings · nvs_store · config · board_config
```

| Module | Responsabilité | Dépend de |
|---|---|---|
| `main.cpp` | Initialise les modules dans l'ordre, lit les boutons, appelle les `update*()` et `networkLoop()`, rafraîchit l'OLED | tous les en-têtes publics |
| `garland_control` | Animations de guirlande (TB6612FNG, PWM), modes, animation d'intro, capteur de mouvement (détection auto PIR/RCWL), réglages guirlande en NVS | `board_config`, `nvs_store` |
| `matrix8x8_control` | État de la matrice, mode Auto, luminosité, ordonnancement (une image toutes les 15 ms), réglages matrice en NVS, API publique | `garland_control` (mode), `nvs_store` |
| `matrix8x8_animations` | Une fonction `animateXxx()` par animation, et les bitmaps 8x8 | `matrix8x8_internal.h` (privé) |
| `matrix_custom` | Animations perso : stockage LittleFS (`/anims/<id>.json`), validation, rendu `animateCustom()`. Voir [MATRIX_ANIMATIONS_FR.md](MATRIX_ANIMATIONS_FR.md) | `matrix8x8_internal.h`, LittleFS |
| `morf_presence` | Écosystème morfSystem : heartbeat morfBeacon (capacité `web_ui`), document `/status`. Émetteur vendoré dans `third_party/morf/beacon-arduino/` | `config.h` |
| `device_settings` | Nom d'appareil (mDNS) et mode d'affichage OLED, avec validation et persistance NVS | `nvs_store` |
| `network_manager` | Wi-Fi multi-réseaux, reconnexion en tâche de fond toutes les 10 s, mDNS, ArduinoOTA ; démarre le serveur web quand le Wi-Fi est là | `web_interface`, `device_settings`, `secrets.h` |
| `web_interface` | Routes HTTP, état JSON, envoi OTA web | garland, matrix, `device_settings`, `display_presenter` |
| `web_pages` / `web_styles.h` | HTML/CSS du tableau de bord et de la page de mise à jour | garland, matrix, `device_settings` |
| `display_oled` | Pilote U8g2 : écran de démarrage, écran d'état, animation décorative. Ne connaît aucun module métier | `board_config` |
| `display_presenter` | Lit l'état guirlande/matrice/appareil, le formate, appelle `display_oled` | garland, matrix, `device_settings`, `display_oled` |
| `nvs_store.h` | Enveloppe RAII de `nvs_open/get/set/commit/close` | NVS ESP-IDF |

## Séquence de démarrage

1. `Serial`, initialisation NVS (effacée si pleine ou incompatible).
2. Boutons attachés.
3. `loadDeviceSettings()` → `setupDisplay()` → écran de démarrage.
4. `setupGarland()` (lance l'intro de 10 s) → `setupMatrix8x8()` (charge ses réglages) → `loadGarlandSettings()`.
5. `networkConnect()` : 10 s maximum, progression sur l'écran de démarrage. En cas de succès, mDNS, ArduinoOTA et serveur web démarrent.
6. `loop()` : boutons → guirlande → matrice → `networkLoop()` → LED heartbeat → rafraîchissement OLED (200 ms).

Sans Wi-Fi au démarrage, la guirlande fonctionne normalement ; `networkLoop()` réessaie toutes les 10 s et démarre les services dès que la connexion aboutit.

## Persistance (NVS)

| Espace de noms | Clés | Propriétaire |
|---|---|---|
| `garland` | `mode`, `animation`, `autoInterval`, `motionDuration` | `garland_control` |
| `garland` | `device_name`, `display_mode` | `device_settings` (même espace, pour la compatibilité) |
| `matrix8x8` | `animation`, `theme`, `brightness`, `anim_interval` | `matrix8x8_control` |

Les ids d'animation et de mode sont vérifiés au chargement (un id invalide est ignoré, la valeur par défaut est conservée) ; l'intervalle de la matrice est borné. `POST /erase` efface toute la partition NVS.

## API web

Toutes les routes sont servies sur le port 80. Les routes qui modifient l'état ou détruisent des données n'acceptent que **POST** (un GET renvoie 405). Les routes de réglage valident leur argument entier et répondent 400 s'il manque ou sort de la plage.

| Route | Méthode | Paramètre | Effet |
|---|---|---|---|
| `/` | GET | | Tableau de bord |
| `/status` | GET | | Détail morfSystem (`morfbeacon/1` : app, version, état, métriques, API offerte) |
| `/healthz` | GET | | Test de vie (200) |
| `/api/state` | GET | | État complet en JSON (animations, mode, luminosité...) |
| `/animation` | GET | `id` 0..`ANIM_COUNT`-1 | Animation de guirlande |
| `/mode` | GET | `id` 0..`MODE_COUNT`-1 | Mode de fonctionnement |
| `/auto_interval` | GET | `ms` | Intervalle Auto guirlande (borné par le setter) |
| `/motion_duration` | GET | `ms` | Durée d'allumage après mouvement |
| `/matrix_animation` | GET | `id` | Animation de matrice |
| `/matrix_theme` | GET | `id` 0..`MATRIX_THEME_COUNT`-1 | Thème joué par le mode Auto ; lance Auto |
| `/matrix_brightness` | GET | `value` 0..255 | Luminosité de la matrice |
| `/matrix_interval` | GET | `ms` | Intervalle Auto matrice |
| `/display_mode` | GET | `id` | Mode OLED (animé / statique / éteint) |
| `/matrix` | GET | | Page de l'éditeur d'animations perso |
| `/api/anims` | GET | | Liste des animations perso (JSON) |
| `/api/anim` | GET | `id` | Une animation perso (JSON) |
| `/api/anim` | POST | `id` (option), corps JSON | Créer / remplacer une animation perso |
| `/api/anim_delete`, `/api/anim_play` | POST | `id` | Supprimer / jouer une animation perso |
| `/api/preview` | POST | JSON `{palette, px}` | Affiche en direct l'image en cours d'édition sur la matrice (expire après 4 s) |
| `/api/preview_stop` | POST | | Arrêter l'aperçu en direct |
| `/device_name` | GET, POST | `name` (POST) | Lire / changer le nom mDNS (`[A-Za-z0-9_-]`, 1-32 car.) |
| `/save`, `/load` | POST | | Sauvegarder / recharger les réglages guirlande et matrice |
| `/erase` | POST | | Effacer la NVS |
| `/reboot` | POST | | Redémarrer |
| `/update` | GET, POST | fichier firmware | Page / envoi OTA |

Il n'y a **aucune authentification** sur l'interface web ni sur l'OTA : à déployer sur un réseau de confiance.

## Ajouter une animation

**Matrice** (`matrix8x8_*`) :

1. Ajouter `MATRIX_ANIM_MONNOM` à l'enum `Matrix8x8Animation` de `matrix8x8_control.h`, **avant** `MATRIX_ANIM_AUTO`.
2. Écrire `void animateMonNom()` dans `matrix8x8_animations.cpp` (avec `setPixel`, `clearMatrix`, `animationStartTime`..., terminer par `matrix.show()`) et la déclarer dans `matrix8x8_internal.h`.
3. Ajouter `{"Mon Nom", animateMonNom, MATRIX_THEME_xxx}` (thème : voir `MatrixTheme`) à la table `ANIMATIONS` de `matrix8x8_control.cpp`, **au même rang que la valeur d'enum**. Un `static_assert` fait échouer la compilation si la table n'a pas exactement `MATRIX_ANIM_COUNT` entrées ; gardez exactement l'ordre de l'enum.

L'interface web, le mode Auto, le cycle par bouton et la persistance reprennent la nouvelle animation depuis la table et l'enum.

**Guirlande** (`garland_control`) : ajouter la valeur d'enum avant `ANIM_AUTO`, un nom dans `animationNames`, la fonction, et son entrée dans `ANIMATION_RUNNERS` (également protégée par un `static_assert`).

## Stockage des fichiers (LittleFS)

Les animations perso sont des fichiers de la partition `spiffs` (1,4 Mo avec `default.csv`), montée par `customBegin()` au démarrage (formatée au premier lancement). Une mise à jour du firmware ne l'efface pas.

## Environnements de compilation

| Environnement | Carte | Notes |
|---|---|---|
| `esp32s3_supermini` (défaut) | `esp32s3-garland-4mb` (perso, `boards/`) | `TARGET_ESP32S3_MINI`, PSRAM activée |
| `esp32s3_mini` | idem | alias (`extends`) |
| `esp32wroom` | `esp32dev` | `TARGET_ESP32_WROOM`, partitions `default.csv` |
| `esp32devkitc` | `esp32dev` | `TARGET_ESP32_CLASSIC` |

`PROJECT_VERSION` et `ENABLE_DEBUG_LOG` sont définis une seule fois dans `[env]`.

## Versionnement

Voir [CHANGELOG_FR.md](../CHANGELOG_FR.md).
