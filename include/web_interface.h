/**
 * @file web_interface.h
 * @brief Serveur web : tableau de bord, API HTTP de pilotage et mise à jour OTA par navigateur
 *
 * Routes (les actions qui modifient l'état ou détruisent des données exigent POST) :
 * | Route                         | Méthode | Rôle                                   |
 * |-------------------------------|---------|----------------------------------------|
 * | /                             | GET     | Tableau de bord HTML                   |
 * | /status                       | GET     | Détail morfSystem (morfbeacon/1)       |
 * | /healthz                      | GET     | Test de vie                            |
 * | /api/state                    | GET     | État complet en JSON                   |
 * | /animation?id=, /mode?id=     | GET     | Guirlande : animation, mode            |
 * | /auto_interval?ms=            | GET     | Intervalle du mode AUTO (guirlande)    |
 * | /motion_duration?ms=          | GET     | Durée d'allumage après détection       |
 * | /matrix_animation?id=         | GET     | Matrice : animation                    |
 * | /matrix_theme?id=           | GET     | Matrice : thème du mode AUTO           |
 * | /matrix_brightness?value=     | GET     | Matrice : luminosité 0-255             |
 * | /matrix_interval?ms=          | GET     | Matrice : intervalle AUTO              |
 * | /display_mode?id=             | GET     | Mode de l'écran OLED                   |
 * | /device_name                  | GET/POST| Nom mDNS (POST : name=)                |
 * | /save, /load, /erase, /reboot | POST    | Persistance et redémarrage             |
 * | /matrix                       | GET     | Éditeur d'animations perso (page)      |
 * | /api/anims                    | GET     | Liste des animations perso (JSON)      |
 * | /api/anim?id=                 | GET     | Une animation perso (JSON)             |
 * | /api/anim[?id=]               | POST    | Créer / remplacer (corps JSON)         |
 * | /api/anim_delete?id=          | POST    | Supprimer une animation perso          |
 * | /api/anim_play?id=            | POST    | Jouer une animation perso              |
 * | /api/preview                 | POST    | Aperçu en direct d'une image (éditeur) |
 * | /api/preview_stop             | POST    | Arrêter l'aperçu en direct             |
 * | /update                       | GET/POST| Page et envoi de firmware (OTA web)    |
 */
#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

/** @brief Enregistre les routes et démarre le serveur (à appeler une fois le WiFi connecté). */
void setupWebServer();

/** @brief Traite les requêtes en attente (non bloquant) ; à appeler à chaque tour de loop(). */
void handleWebClient();

#endif // WEB_INTERFACE_H
