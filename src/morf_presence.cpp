/**
 * @file morf_presence.cpp
 * @brief Voir morf_presence.h
 */
#include "morf_presence.h"

#include "config.h"
#include "../third_party/morf/beacon-arduino/morfbeacon_emitter.h"

namespace {

morfbeacon::Emitter presence;

/// API offerte au parc, servie dans le champ « api » de /status (lue seulement à la demande).
/// Sélection volontaire : lectures uniquement ; les routes d'écriture, l'OTA et les pages ne sont pas listées.
const char API_JSON[] PROGMEM =
    "{\"base\":\"/api\",\"endpoints\":["
      "{\"method\":\"GET\",\"path\":\"/api/state\",\"summary\":\"etat courant : animations, mode, luminosite, detection\"},"
      "{\"method\":\"GET\",\"path\":\"/api/anims\",\"summary\":\"animations personnalisees de la matrice\"}"
    "]}";

}  // namespace

void morfPresenceBegin() {
    // Les champs sont renseignés même si l'émission est coupée : /status s'en sert.
    presence.appName    = PROJECT_NAME;
    presence.version    = PROJECT_VERSION;
    presence.statusPort = 80;
    presence.webUi      = true;  // capacité « web_ui » : un observateur peut proposer un lien vers l'interface
#if MORF_ECOSYSTEM_ENABLED
    presence.begin();
#else
    LOG_PRINTLN("morfSystem neutralisé (MORF_ECOSYSTEM_ENABLED=0) : pas de heartbeat morfBeacon");
#endif
}

void morfPresenceUpdate() {
#if MORF_ECOSYSTEM_ENABLED
    presence.update();
#endif
}

String morfStatusJson() {
    // Métriques de santé volatiles : leur déclin annonce un figeage (uptime_s est déjà émis par le format)
    char metrics[80];
    snprintf(metrics, sizeof(metrics), "{\"free_heap_b\":%u,\"free_block_b\":%u}",
             (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
    return morfbeacon::buildStatusJson(presence, "/", PROJECT_NAME,
                                       "Guirlande LED et matrice 8x8 : animations, modes, editeur.",
                                       String(metrics), FPSTR(API_JSON));
}
