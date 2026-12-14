/**
 * @file display_presenter.cpp
 * @brief Voir display_presenter.h
 */
#include "display_presenter.h"

#include <WiFi.h>
#include "config.h"
#include "device_settings.h"
#include "display_oled.h"
#include "garland_control.h"
#include "matrix8x8_control.h"

namespace {

/** Nom affiché : « Aut: <actif> » si l'animation sélectionnée est AUTO, sinon le nom sélectionné. */
void formatLabel(char* out, size_t size, bool isAuto, const char* selectedName, const char* activeName) {
    if (isAuto) {
        snprintf(out, size, "Aut: %s", activeName);
    } else {
        snprintf(out, size, "%s", selectedName);
    }
}

}  // namespace

void refreshDisplay() {
    char garland[48];
    formatLabel(garland, sizeof(garland), getGarlandAnimation() == ANIM_AUTO,
                getGarlandAnimationName(), getGarlandAnimationNameById(getActiveAnimation()));

    char matrix[48];
    formatLabel(matrix, sizeof(matrix), getMatrix8x8Animation() == MATRIX_ANIM_AUTO,
                getMatrix8x8AnimationName(), getMatrix8x8AnimationNameById(getActiveMatrix8x8Animation()));

    char mDns[MAX_DEVICE_NAME_LEN + 8];
    snprintf(mDns, sizeof(mDns), "%s.local", getDeviceName());

    displayScreenByMode(WiFi.SSID().c_str(), WiFi.localIP(), getGarlandModeName(), garland, matrix, mDns);
}
