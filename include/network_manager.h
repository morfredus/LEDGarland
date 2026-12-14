/**
 * @file network_manager.h
 * @brief Connexion WiFi multi-réseaux, mDNS, ArduinoOTA et démarrage du serveur web
 *
 * Usage : networkConnect() une fois dans setup(), networkLoop() à chaque tour de loop().
 * Les services (mDNS, OTA, web) démarrent dès que le WiFi est disponible, même si la
 * connexion n'aboutit qu'après le démarrage ; en cas de coupure, la reconnexion est
 * retentée toutes les 10 secondes sans bloquer.
 */
#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

/**
 * @brief Tente la connexion WiFi au démarrage (bloquant, ~10 s maximum).
 * @param onProgress appelé avec l'avancement 0..100 (peut être nul)
 * @return true si connecté
 */
bool networkConnect(void (*onProgress)(int percent));

/** @brief À appeler à chaque tour de loop() : sert les requêtes web/OTA ou relance le WiFi. */
void networkLoop();

#endif // NETWORK_MANAGER_H
