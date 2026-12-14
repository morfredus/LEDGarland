/**
 * @file display_oled.h
 * @brief Pilote de l'écran OLED (U8g2) : écrans de démarrage, d'état et animation décorative
 *
 * Ce module ne connaît aucun module métier ; l'état à afficher lui est passé en paramètres
 * (voir display_presenter.h pour la composition de cet état).
 */
#ifndef DISPLAY_OLED_H
#define DISPLAY_OLED_H

#include <Arduino.h>
#include <IPAddress.h>

/** @brief Initialise le bus I2C et l'écran. */
void setupDisplay();

/**
 * @brief Écran de démarrage avec barre de progression WiFi.
 * @param wifiProgress 0..100, ou négatif pour n'afficher aucune barre
 */
void displayBootScreen(const char* projectName, const char* projectVersion, int wifiProgress);

/** @brief Affiche l'écran d'état selon le mode d'affichage courant (animé, statique ou éteint). */
void displayScreenByMode(const char* ssid, IPAddress ip, const char* modeName, const char* animationName,
                         const char* matrixAnimationName, const char* mDnsName);

/** @brief Anime le visuel associé à l'animation courante (utilisé en mode animé). */
void updateAnimationVisual(const char* animationName, bool hasMatrix);

#endif // DISPLAY_OLED_H
