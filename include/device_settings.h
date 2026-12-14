/**
 * @file device_settings.h
 * @brief Réglages de l'appareil indépendants des animations : nom mDNS et mode de l'écran OLED
 *
 * Persistés dans NVS (espace de noms "device"). Séparés de garland_control pour
 * que le module guirlande ne s'occupe que de la guirlande.
 */
#ifndef DEVICE_SETTINGS_H
#define DEVICE_SETTINGS_H

#include "config.h"

/** @brief Charge nom d'appareil et mode d'affichage depuis NVS (valeurs par défaut sinon). */
void loadDeviceSettings();

// --- Nom d'appareil (mDNS : <nom>.local) ---

/** @return nom courant (jamais nul) */
const char* getDeviceName();

/**
 * @brief Valide un nom : 1 à MAX_DEVICE_NAME_LEN caractères [A-Za-z0-9_-], sans tiret en début/fin.
 */
bool isValidDeviceName(const char* name);

/** @brief Change et persiste le nom. @return false si le nom est invalide (rien n'est modifié). */
bool setDeviceName(const char* name);

// --- Mode d'affichage de l'écran OLED ---

DisplayMode getDisplayMode();

/** @brief Change et persiste le mode. Les valeurs hors plage sont ignorées. */
void setDisplayMode(DisplayMode mode);

const char* getDisplayModeName();
const char* getDisplayModeNameById(int id);

#endif // DEVICE_SETTINGS_H
