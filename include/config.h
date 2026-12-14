/**
 * @file config.h
 * @brief Configuration globale du projet
 * @date 2026-01-23
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>  // Serial, utilisé par les macros LOG_*

// --- Configuration Globale ---
#define SERIAL_BAUD_RATE 115200
#define WIFI_TIMEOUT_MS  10000 // 10 secondes pour tenter la connexion

// --- Configuration mDNS (Nom unique d'accès) ---
#define DEFAULT_DEVICE_NAME "garland"  // Nom par défaut pour mDNS (ex: garland.local)
#define MAX_DEVICE_NAME_LEN 32         // Longueur maximale du nom d'appareil

// --- Configuration Durées d'animations (en millisecondes) ---
#define DEFAULT_GARLAND_ANIM_INTERVAL 30000  // Intervalle par défaut guirlande (mode AUTO)
#define DEFAULT_MATRIX_ANIM_INTERVAL 30000   // Intervalle par défaut matrice (mode AUTO)
#define MOTION_TRIGGER_DEFAULT 30000         // Durée d'allumage après détection mouvement
#define MIN_ANIMATION_INTERVAL 5000          // Minimum : 5 secondes
#define MAX_ANIMATION_INTERVAL 300000        // Maximum : 5 minutes

// --- Écosystème morfSystem ---
// MORF_ECOSYSTEM_ENABLED = 0 coupe l'annonce de présence (heartbeat morfBeacon) : à utiliser sur
// un banc de test pour que l'appareil n'apparaisse pas dans le parc. LEDGarland reste 100 %
// autonome dans les deux cas, et /status et /healthz restent servis.
#ifndef MORF_ECOSYSTEM_ENABLED
#define MORF_ECOSYSTEM_ENABLED 1
#endif

// Debug : activé par le flag -D ENABLE_DEBUG_LOG (platformio.ini)

#ifdef ENABLE_DEBUG_LOG
    #define LOG_PRINT(...) Serial.print(__VA_ARGS__)
    #define LOG_PRINTLN(...) Serial.println(__VA_ARGS__)
    #define LOG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
    #define LOG_PRINT(...)
    #define LOG_PRINTLN(...)
    #define LOG_PRINTF(...)
#endif

// --- Configuration Affichage OLED uniquement ---
#define HAS_OLED_U8G2

// --- Configuration écran OLED ---
// Choisir la taille de l'écran : 64 (par défaut) ou 32

#define OLED_WIDTH  128
// Pour forcer le 128x32, décommenter la ligne suivante :
//#define OLED_HEIGHT 32
// Correction : suppression de la double définition de OLED_HEIGHT
#ifndef OLED_HEIGHT
#define OLED_HEIGHT 64
#endif
// --- Rotation OLED ---
// Valeurs possibles : U8G2_R0, U8G2_R1, U8G2_R2, U8G2_R3
// U8G2_R0 = 0°   (orientation normale)
// U8G2_R1 = 90°  (rotation horaire)
// U8G2_R2 = 180° (rotation à l'envers)
// U8G2_R3 = 270° (rotation antihoraire)
#define OLED_ROTATION U8G2_R2
#define DEFAULT_DISPLAY_MODE DISPLAY_MODE_ANIMATED // Mode d'affichage par défaut (animé/statique/éteint)

#ifndef DISPLAY_MODE_ENUM
#define DISPLAY_MODE_ENUM
/**
 * @enum DisplayMode
 * @brief Modes d'affichage de l'écran OLED
 */
enum DisplayMode {
    DISPLAY_MODE_ANIMATED = 0,   // Affichage animé (IP + Mode)
    DISPLAY_MODE_STATIC,         // Affichage statique (identique OLED)
    DISPLAY_MODE_OFF,            // Écran complètement éteint
    DISPLAY_MODE_COUNT
};
#endif
#endif
