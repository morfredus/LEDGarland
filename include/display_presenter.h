/**
 * @file display_presenter.h
 * @brief Compose l'état courant (WiFi, mode, animations) et le montre sur l'écran OLED
 *
 * Fait le lien entre les modules métier (guirlande, matrice, réglages) et le
 * pilote d'écran display_oled, qui ne connaît lui aucun de ces modules.
 */
#ifndef DISPLAY_PRESENTER_H
#define DISPLAY_PRESENTER_H

/** @brief Redessine l'écran selon le mode d'affichage ; en mode AUTO, affiche « Aut: <animation active> ». */
void refreshDisplay();

#endif // DISPLAY_PRESENTER_H
