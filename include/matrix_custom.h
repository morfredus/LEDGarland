/**
 * @file matrix_custom.h
 * @brief Animations personnalisées de la matrice 8x8 : stockage en flash (LittleFS) et lecture
 *
 * Une animation perso est une suite d'images (frames) de 8x8 pixels, chaque pixel désignant
 * une couleur d'une palette ; chaque image a sa durée. Elles sont créées avec l'éditeur web
 * (/matrix) et enregistrées dans `/anims/<id>.json` :
 *
 * @code{.json}
 * {"name":"Coeur","palette":["#000000","#ff0000"],
 *  "frames":[{"ms":400,"px":"0000000001100110...64 caractères..."}, ...]}
 * @endcode
 *
 * `px` contient 64 caractères hexadécimaux (index dans la palette, ligne par ligne,
 * de haut en bas) ; l'index 0 est la couleur d'extinction par convention de l'éditeur.
 * Limites : voir les constantes ci-dessous (validées à l'enregistrement).
 */
#ifndef MATRIX_CUSTOM_H
#define MATRIX_CUSTOM_H

#include <Arduino.h>

inline constexpr uint8_t CUSTOM_MAX_ANIMATIONS = 16;  ///< Nombre d'emplacements (ids 0..15)
inline constexpr uint8_t CUSTOM_MAX_FRAMES = 32;      ///< Images par animation
inline constexpr uint8_t CUSTOM_MAX_COLORS = 16;      ///< Couleurs de la palette
inline constexpr uint8_t CUSTOM_NAME_MAX = 20;        ///< Longueur max du nom
inline constexpr uint16_t CUSTOM_MIN_FRAME_MS = 40;   ///< Durée mini d'une image
inline constexpr uint16_t CUSTOM_MAX_FRAME_MS = 10000;///< Durée maxi d'une image
inline constexpr size_t CUSTOM_MAX_JSON_BYTES = 6144; ///< Taille max d'une animation envoyée

// --- Stockage ---

/** @brief Monte LittleFS (formaté au premier démarrage) et indexe les animations. À appeler une fois au boot. */
bool customBegin();

/** @return nombre d'animations perso enregistrées */
uint8_t customCount();

/** @return true si l'emplacement `id` contient une animation */
bool customExists(uint8_t id);

/** @return nom de l'animation `id` ("" si absente) */
const char* customName(uint8_t id);

/** @return JSON `[{"id":0,"name":"...","frames":4}, ...]` */
String customListJson();

/** @brief Lit le JSON complet d'une animation. @return false si elle n'existe pas. */
bool customRead(uint8_t id, String& json);

/**
 * @brief Valide et enregistre une animation.
 * @param id emplacement à remplacer, ou -1 pour en créer une (premier emplacement libre)
 * @param json corps JSON (voir en-tête du fichier)
 * @param[out] savedId emplacement utilisé
 * @return nullptr si OK, sinon un message d'erreur lisible
 */
const char* customSave(int id, const char* json, uint8_t& savedId);

/** @brief Supprime une animation (et la désélectionne si elle jouait). @return false si absente. */
bool customDelete(uint8_t id);

// --- Lecture sur la matrice ---

/** @brief Charge l'animation `id` pour la jouer (rejoue depuis la première image). @return false si absente. */
bool customSelect(uint8_t id);

/** @return id de l'animation chargée, ou -1 */
int customSelected();

/** @return id de l'animation qui suit `fromId` (en bouclant), ou -1 s'il n'y en a aucune */
int customNextId(int fromId);

// --- Aperçu en direct (éditeur) ---

inline constexpr unsigned long CUSTOM_PREVIEW_TIMEOUT_MS = 4000;  ///< Sans nouvelle image reçue, l'aperçu s'arrête

/**
 * @brief Affiche sur la matrice l'image en cours d'édition, sans l'enregistrer
 * @param json `{"palette":["#rrggbb",...],"px":"<64 caractères hexa>"}`
 * @return nullptr si OK, sinon un message d'erreur
 *
 * L'aperçu prend le pas sur toute animation tant que l'éditeur renvoie des images
 * (au moins une fois par CUSTOM_PREVIEW_TIMEOUT_MS) ; il s'éteint ensuite de lui-même.
 */
const char* customPreview(const char* json);

/** @brief Arrête l'aperçu immédiatement (l'animation normale reprend). */
void customPreviewStop();

/** @brief Si un aperçu est actif, le dessine sur la matrice. @return true s'il a pris la main. */
bool customPreviewRender();

#endif // MATRIX_CUSTOM_H
