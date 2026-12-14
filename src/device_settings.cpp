/**
 * @file device_settings.cpp
 * @brief Nom d'appareil et mode d'affichage OLED (voir device_settings.h)
 */
#include "device_settings.h"

#include <cstring>
#include "nvs_store.h"

namespace {

constexpr const char* NVS_NS = "garland";  // Espace conservé pour rester compatible avec les anciennes versions

char deviceName[MAX_DEVICE_NAME_LEN + 1] = DEFAULT_DEVICE_NAME;
DisplayMode displayMode = DEFAULT_DISPLAY_MODE;

void copyName(const char* name) {
    strncpy(deviceName, name, MAX_DEVICE_NAME_LEN);
    deviceName[MAX_DEVICE_NAME_LEN] = '\0';
}

bool isNameChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
}

constexpr const char* DISPLAY_MODE_NAMES[DISPLAY_MODE_COUNT] = {"Animé", "Statique", "Éteint"};

}  // namespace

void loadDeviceSettings() {
    copyName(DEFAULT_DEVICE_NAME);
    NvsStore nvs(NVS_NS, NvsStore::ReadOnly);
    if (!nvs) return;

    char name[MAX_DEVICE_NAME_LEN + 1];
    if (nvs.getString("device_name", name, sizeof(name)) && isValidDeviceName(name)) {
        copyName(name);
        LOG_PRINTF("✓ Nom d'appareil restauré: %s\n", deviceName);
    }

    int32_t mode = 0;
    if (nvs.get("display_mode", mode) && mode >= 0 && mode < DISPLAY_MODE_COUNT) {
        displayMode = static_cast<DisplayMode>(mode);
    }
}

const char* getDeviceName() { return deviceName; }

bool isValidDeviceName(const char* name) {
    if (!name) return false;
    const size_t len = strlen(name);
    if (len == 0 || len > MAX_DEVICE_NAME_LEN) return false;
    for (size_t i = 0; i < len; i++) {
        if (!isNameChar(name[i])) return false;
    }
    return name[0] != '-' && name[len - 1] != '-';
}

bool setDeviceName(const char* name) {
    if (!isValidDeviceName(name)) {
        LOG_PRINTLN("✗ Nom d'appareil invalide");
        return false;
    }
    copyName(name);

    NvsStore nvs(NVS_NS, NvsStore::ReadWrite);
    nvs.setString("device_name", deviceName);
    LOG_PRINTLN(nvs.commit() ? "✓ Nom d'appareil sauvegardé en NVS" : "✗ Erreur lors de la sauvegarde du nom d'appareil");
    return true;
}

DisplayMode getDisplayMode() { return displayMode; }

void setDisplayMode(DisplayMode mode) {
    if (mode < 0 || mode >= DISPLAY_MODE_COUNT) return;
    displayMode = mode;
    NvsStore nvs(NVS_NS, NvsStore::ReadWrite);
    nvs.set("display_mode", static_cast<int32_t>(displayMode));
    nvs.commit();
}

const char* getDisplayModeNameById(int id) {
    return (id >= 0 && id < DISPLAY_MODE_COUNT) ? DISPLAY_MODE_NAMES[id] : "Inconnu";
}

const char* getDisplayModeName() { return getDisplayModeNameById(displayMode); }
