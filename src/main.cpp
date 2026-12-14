/**
 * @file main.cpp
 * @brief Point d'entrée : initialisation des modules, boutons physiques et boucle principale
 *
 * Répartition des responsabilités :
 *  - garland_control / matrix8x8_control : animations
 *  - device_settings                     : nom mDNS, mode d'écran (NVS)
 *  - network_manager / web_interface     : WiFi, mDNS, OTA, serveur web
 *  - display_oled / display_presenter    : écran
 * Ce fichier ne fait que les assembler.
 */
#include <Arduino.h>
#include <OneButton.h>
#include <WiFi.h>
#include <nvs_flash.h>

#include "board_config.h"
#include "config.h"
#include "device_settings.h"
#include "display_oled.h"
#include "display_presenter.h"
#include "garland_control.h"
#include "matrix8x8_control.h"
#include "network_manager.h"

namespace {

constexpr unsigned long HEARTBEAT_INTERVAL_MS = 1000;       ///< Clignotement de la LED intégrée
constexpr unsigned long DISPLAY_REFRESH_INTERVAL_MS = 200;  ///< Rafraîchissement de l'écran animé (limite la charge I2C)
constexpr unsigned long BOOT_LONG_PRESS_MS = 1000;          ///< Appui long BOOT = redémarrage

OneButton btnBoot(BUTTON_BOOT, true);  ///< Appui long : redémarrage
OneButton btn1(BUTTON_1, true);        ///< 1 clic : animation guirlande, 2 clics : animation matrice, appui long : mode

void onBootLongPress() {
    LOG_PRINTLN(">> APPUI LONG BOOT détecté ! Redémarrage...");
    delay(1000);
    ESP.restart();
}

void onBtn1Click() {
    nextGarlandAnimation();
    LOG_PRINTF("[CHANGE] - Garland - %s (button)\n", getGarlandAnimationName());
    refreshDisplay();
}

void onBtn1DoubleClick() {
    nextMatrix8x8Animation();
    LOG_PRINTF("[CHANGE] - Matrix - %s (button)\n", getMatrix8x8AnimationName());
    refreshDisplay();
}

void onBtn1LongPress() {
    nextGarlandMode();
    LOG_PRINTF("[CHANGE] - Mode - %s (button)\n", getGarlandModeName());
    refreshDisplay();
}

void onWifiProgress(int percent) {
    displayBootScreen(PROJECT_NAME, PROJECT_VERSION, percent);
}

/** Initialise NVS ; l'efface s'il est plein ou d'une version incompatible. */
void initNvs() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
}

}  // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(1000);  // Laisse le temps au port USB série de s'ouvrir

    initNvs();

    btnBoot.attachLongPressStart(onBootLongPress);
    btnBoot.setPressMs(BOOT_LONG_PRESS_MS);
    btn1.attachClick(onBtn1Click);
    btn1.attachDoubleClick(onBtn1DoubleClick);
    btn1.attachLongPressStart(onBtn1LongPress);

    // L'écran passe en premier pour afficher la progression du WiFi
    loadDeviceSettings();
    setupDisplay();
    displayBootScreen(PROJECT_NAME, PROJECT_VERSION, -1);

    setupGarland();
    setupMatrix8x8();
    loadGarlandSettings();

    if (networkConnect(onWifiProgress)) {
        refreshDisplay();
        delay(2000);  // Laisse lire l'écran de connexion
    }

#ifdef LED_BUILTIN
    pinMode(LED_BUILTIN, OUTPUT);
#endif
}

void loop() {
    // Doit tourner vite : boutons et animations sont cadencés par millis(), jamais par delay()
    btnBoot.tick();
    btn1.tick();
    updateGarland();
    updateMatrix8x8();
    networkLoop();

    const unsigned long now = millis();

#ifdef LED_BUILTIN
    static unsigned long lastHeartbeat = 0;
    if (now - lastHeartbeat >= HEARTBEAT_INTERVAL_MS) {
        lastHeartbeat = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
#endif

    static unsigned long lastDisplayRefresh = 0;
    if (now - lastDisplayRefresh >= DISPLAY_REFRESH_INTERVAL_MS) {
        lastDisplayRefresh = now;
        if (getDisplayMode() == DISPLAY_MODE_ANIMATED && WiFi.status() == WL_CONNECTED) refreshDisplay();
    }

    yield();  // Laisse respirer le watchdog
}
