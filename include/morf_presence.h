/**
 * @file morf_presence.h
 * @brief Participation à l'écosystème morfSystem : annonce de présence (morfBeacon) et document /status
 *
 * LEDGarland s'annonce sur le réseau local par un heartbeat UDP (`morfbeacon/1`, port 45454,
 * toutes les 15 s) en déclarant la capacité `web_ui`. Le détail (version, état, API offerte)
 * est lu à la demande sur `GET /status`, et `GET /healthz` indique que l'appareil est vivant.
 *
 * L'appareil reste entièrement autonome : sans récepteur sur le réseau, ou avec
 * MORF_ECOSYSTEM_ENABLED = 0, rien ne change pour l'utilisateur.
 */
#ifndef MORF_PRESENCE_H
#define MORF_PRESENCE_H

#include <Arduino.h>

/** @brief Renseigne l'identité annoncée et démarre l'émission (sans effet sur le heartbeat si MORF_ECOSYSTEM_ENABLED = 0). */
void morfPresenceBegin();

/** @brief À appeler à chaque tour de loop() : émet le heartbeat toutes les 15 s (ne fait rien hors Wi-Fi). */
void morfPresenceUpdate();

/** @return corps JSON de GET /status (format morfbeacon/1) */
String morfStatusJson();

#endif // MORF_PRESENCE_H
