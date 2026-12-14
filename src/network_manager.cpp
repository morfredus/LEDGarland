/**
 * @file network_manager.cpp
 * @brief Voir network_manager.h
 */
#include "network_manager.h"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiMulti.h>

#include "config.h"
#include "device_settings.h"
#include "morf_presence.h"
#include "secrets.h"
#include "web_interface.h"

namespace {

constexpr int CONNECT_ATTEMPTS = WIFI_TIMEOUT_MS / 500;  // un essai toutes les 500 ms
constexpr unsigned long RECONNECT_INTERVAL_MS = 10000;

WiFiMulti wifiMulti;
bool servicesStarted = false;

void startServices() {
    const char* name = getDeviceName();
    if (MDNS.begin(name)) {
        LOG_PRINTF("✓ mDNS démarré : %s.local\n", name);
        MDNS.addService("http", "tcp", 80);
    } else {
        LOG_PRINTLN("✗ Erreur démarrage mDNS");
    }

    ArduinoOTA.setHostname(name);
    ArduinoOTA.onStart([]() { LOG_PRINTLN("[OTA] Start updating..."); });
    ArduinoOTA.onEnd([]() { LOG_PRINTLN("[OTA] Update finished!"); });
    ArduinoOTA.onError([](ota_error_t error) { LOG_PRINTF("[OTA] Error[%u]\n", error); });
    ArduinoOTA.begin();

    setupWebServer();
    morfPresenceBegin();
    servicesStarted = true;
}

}  // namespace

bool networkConnect(void (*onProgress)(int percent)) {
    LOG_PRINTLN("--- Démarrage WiFiMulti ---");
    for (size_t i = 0; i < WIFI_NETWORKS_COUNT; i++) {
        wifiMulti.addAP(WIFI_NETWORKS[i][0], WIFI_NETWORKS[i][1]);
    }
    WiFi.setHostname(getDeviceName());  // nom d'hôte annoncé par morfBeacon et vu par le routeur
    WiFi.setAutoReconnect(true);

    LOG_PRINT("Connexion WiFi en cours...");
    if (onProgress) onProgress(0);

    for (int attempt = 1; wifiMulti.run() != WL_CONNECTED && attempt <= CONNECT_ATTEMPTS; attempt++) {
        delay(500);
        if (onProgress) onProgress(attempt * 100 / CONNECT_ATTEMPTS);
        LOG_PRINT(".");
    }

    if (WiFi.status() != WL_CONNECTED) {
        LOG_PRINTLN(" Echec ! (nouvelle tentative en arrière-plan)");
        return false;
    }
    LOG_PRINTLN(" OK !");
    LOG_PRINT("SSID: "); LOG_PRINTLN(WiFi.SSID());
    LOG_PRINT("IP: "); LOG_PRINTLN(WiFi.localIP());
    startServices();
    return true;
}

void networkLoop() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!servicesStarted) startServices();
        handleWebClient();
        ArduinoOTA.handle();
        morfPresenceUpdate();
        return;
    }
    static unsigned long lastAttempt = 0;
    if (millis() - lastAttempt >= RECONNECT_INTERVAL_MS) {
        lastAttempt = millis();
        wifiMulti.run();
    }
}
