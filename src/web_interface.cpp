
#include <climits>
#include <WebServer.h>
#include <Update.h>
#include <ESPmDNS.h>
#include "matrix8x8_control.h"

#include "web_pages.h"
#include "garland_control.h"
#include "config.h"

#include "display_oled.h"
#include "display_presenter.h"
#include "matrix_custom.h"
#include "morf_presence.h"
#include "web_editor_page.h"
#include "web_styles.h"
#include "device_settings.h"
#include "web_interface.h"
#include <ArduinoJson.h>
#include <nvs_flash.h>

static WebServer server(80);

// Les actions qui modifient l'état ou détruisent des données n'acceptent que POST
#define REQUIRE_POST() do { if (server.method() != HTTP_POST) { server.send(405, "text/plain", "Use POST"); return; } } while (0)

static void handleRoot() {
    uint32_t chipId = 0;
    for(int i=0; i<17; i=i+8) {
        chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
    }
    uint32_t flashSize = ESP.getFlashChipSize();
    uint32_t flashSpeed = ESP.getFlashChipSpeed() / 1000000;
    uint32_t heapSize = ESP.getHeapSize();
    uint32_t freeHeap = ESP.getFreeHeap();
    uint32_t psramSize = ESP.getPsramSize();
    uint32_t freePsram = ESP.getFreePsram();
    uint32_t cpuFreq = ESP.getCpuFreqMHz();
    String html = generateDashboardPage(
        chipId, flashSize, flashSpeed,
        heapSize, freeHeap,
        psramSize, freePsram,
        cpuFreq
    );
    server.send(200, "text/html", html);
    LOG_PRINTLN("Web page served");
}

static void handleReboot() {
    REQUIRE_POST();
    server.send(200, "text/plain", "Rebooting in progress...");
    LOG_PRINTLN("Reboot requested via web");
    delay(1000);
    ESP.restart();

}

/**
 * Lit l'argument entier `arg` de la requête, vérifie qu'il est dans [min, max], l'applique, puis répond.
 * Évite de répéter la validation dans chaque route de réglage.
 */
static void applyIntArg(const char* arg, long min, long max, void (*apply)(long), const char* okMessage) {
    if (!server.hasArg(arg)) {
        server.send(400, "text/plain", "Missing parameter");
        return;
    }
    const long value = server.arg(arg).toInt();
    if (value < min || value > max) {
        server.send(400, "text/plain", "Value out of range");
        return;
    }
    apply(value);
    server.send(200, "text/plain", okMessage);
}

/** GET /api/state : état courant de l'appareil (animations, mode, luminosité...). */
static void handleState() {
    JsonDocument doc;
    doc["animation"] = getGarlandAnimationName();
    doc["animation_id"] = (int)getGarlandAnimation();
    doc["mode"] = getGarlandModeName();
    doc["mode_id"] = (int)getGarlandMode();
    doc["motion_detected"] = isMotionDetected();
    doc["auto_interval_ms"] = getAutoAnimationIntervalMs();
    doc["motion_duration_ms"] = getMotionTriggerDurationMs();
    doc["matrix_animation"] = getMatrix8x8AnimationName();
    doc["matrix_animation_id"] = (int)getMatrix8x8Animation();
    doc["matrix_theme"] = getMatrix8x8ThemeNameById(getMatrix8x8Theme());
    doc["matrix_theme_id"] = (int)getMatrix8x8Theme();
    doc["matrix_brightness"] = getMatrix8x8Brightness();
    doc["matrix_interval_ms"] = getMatrix8x8AnimationIntervalMs();
    doc["display_mode"] = getDisplayModeName();
    doc["display_mode_id"] = (int)getDisplayMode();
    doc["device_name"] = getDeviceName();
    doc["ip"] = WiFi.localIP().toString();
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

static void handleSaveSettings() {
    REQUIRE_POST();
    saveGarlandSettings();
    saveMatrix8x8Settings();
    server.send(200, "text/plain", "Settings saved (garland + matrix)");
}

static void handleLoadSettings() {
    REQUIRE_POST();
    loadGarlandSettings();
    loadMatrix8x8Settings();
    server.send(200, "text/plain", "Settings reloaded (garland + matrix)");
}

static void handleEraseSettings() {
    REQUIRE_POST();
    nvs_flash_erase();
    nvs_flash_init();
    server.send(200, "text/plain", "Settings erased");
}

static void handleOTAPage() {
    String html = generateOTAPage();
    server.send(200, "text/html", html);
}

static void handleOTAUpload() {
    static bool otaStarted = false;
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        LOG_PRINTF("[OTA] Update Start: %s\n", upload.filename.c_str());
        otaStarted = Update.begin(UPDATE_SIZE_UNKNOWN);
        if (!otaStarted) {
            LOG_PRINTLN("[OTA] Error: begin failed");
            Update.printError(Serial);
        }
    } else if (!otaStarted) {
        return; // begin() a échoué : ignorer le reste de l'upload (handleOTAUploadComplete renverra l'erreur)
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            LOG_PRINTLN("[OTA] Error: Write failed");
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            LOG_PRINTF("[OTA] Update Success: %u bytes\n", upload.totalSize);
        } else {
            LOG_PRINTLN("[OTA] Update Failed");
            Update.printError(Serial);
        }
        otaStarted = false;
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
        otaStarted = false;
        LOG_PRINTLN("[OTA] Upload aborted");
    }
}

static void handleOTAUploadComplete() {
    if (Update.hasError()) {
        String error = "Update Failed: ";
        error += Update.errorString();
        server.send(500, "text/plain", error);
        LOG_PRINTF("[OTA] Error: %s\n", error.c_str());
    } else {
        server.send(200, "text/plain", "Update Success! Rebooting...");
        LOG_PRINTLN("[OTA] Success! Rebooting...");
        delay(1000);
        ESP.restart();
    }
}

static void handleNotFound() {
    server.send(404, "text/plain", "Page not found");
}

static void handleGetDeviceName() {
    JsonDocument doc;
    doc["device_name"] = getDeviceName();
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

static void handleSetDeviceName() {
    if (!server.hasArg("name")) {
        server.send(400, "text/plain", "Missing 'name' parameter");
        return;
    }
    
    String newName = server.arg("name");
    
    if (setDeviceName(newName.c_str())) {
        // Redémarrer mDNS avec le nouveau nom
        MDNS.end();
        if (MDNS.begin(getDeviceName())) {
            MDNS.addService("http", "tcp", 80);
            server.send(200, "text/plain", "Device name updated. Accessible at http://" + String(getDeviceName()) + ".local");
            LOG_PRINTF("✓ mDNS restarted with new name: %s.local\n", getDeviceName());
        } else {
            server.send(200, "text/plain", "Name saved but mDNS error. Reboot required.");
            LOG_PRINTLN("✗ Error during mDNS restart");
        }
    } else {
        server.send(400, "text/plain", "Invalid name. Use only letters, numbers, dashes and underscores (max 32 characters)");
    }
}

// --- Animations personnalisées (éditeur /matrix) ---

/** Lit et valide l'argument `id` (emplacement d'animation perso). */
static bool customIdArg(uint8_t& id) {
    if (!server.hasArg("id")) return false;
    const long v = server.arg("id").toInt();
    if (v < 0 || v >= CUSTOM_MAX_ANIMATIONS) return false;
    id = static_cast<uint8_t>(v);
    return true;
}

/** Page de l'éditeur : statique, envoyée en morceaux autour de la feuille de style du tableau de bord. */
static void handleMatrixPage() {
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "");
    server.sendContent(EDITOR_PAGE_HEAD);
    server.sendContent(WEB_STYLES);
    server.sendContent(EDITOR_PAGE_BODY);
    server.sendContent("");
}

static void handleAnimList() {
    server.send(200, "application/json", customListJson());
}

static void handleAnimGet() {
    uint8_t id;
    String json;
    if (!customIdArg(id) || !customRead(id, json)) {
        server.send(404, "text/plain", "Animation introuvable");
        return;
    }
    server.send(200, "application/json", json);
}

/** POST /api/anim[?id=N] : corps JSON ; crée une animation, ou remplace celle de l'emplacement N. */
static void handleAnimSave() {
    REQUIRE_POST();
    int id = -1;
    if (server.hasArg("id")) {
        uint8_t slot;
        if (!customIdArg(slot)) {
            server.send(400, "text/plain", "Emplacement invalide");
            return;
        }
        id = slot;
    }
    uint8_t saved = 0;
    if (const char* err = customSave(id, server.arg("plain").c_str(), saved)) {
        server.send(400, "text/plain", err);
        return;
    }
    server.send(200, "application/json", "{\"id\":" + String(saved) + "}");
}

static void handleAnimDelete() {
    REQUIRE_POST();
    uint8_t id;
    if (!customIdArg(id) || !deleteMatrix8x8Custom(id)) {
        server.send(404, "text/plain", "Animation introuvable");
        return;
    }
    refreshDisplay();
    server.send(200, "text/plain", "Animation deleted");
}

/** POST /api/preview : corps JSON {palette, px}. Renvoyé en continu par l'éditeur tant qu'il est ouvert. */
static void handleAnimPreview() {
    REQUIRE_POST();
    if (const char* err = customPreview(server.arg("plain").c_str())) {
        server.send(400, "text/plain", err);
        return;
    }
    server.send(204);
}

static void handleAnimPreviewStop() {
    REQUIRE_POST();
    customPreviewStop();
    server.send(204);
}

static void handleAnimPlay() {
    REQUIRE_POST();
    uint8_t id;
    if (!customIdArg(id) || !playMatrix8x8Custom(id)) {
        server.send(404, "text/plain", "Animation introuvable");
        return;
    }
    refreshDisplay();
    server.send(200, "text/plain", "Playing");
}

void setupWebServer() {
    server.on("/", handleRoot);
    server.on("/reboot", handleReboot);
    server.on("/save", handleSaveSettings);
    server.on("/load", handleLoadSettings);
    server.on("/erase", handleEraseSettings);
    // Contrat morfSystem : détail de l'appareil et test de vie
    server.on("/status", HTTP_GET, []() { server.send(200, "application/json", morfStatusJson()); });
    server.on("/healthz", HTTP_GET, []() { server.send(200, "application/json", "{\"status\":\"ok\"}"); });
    server.on("/api/state", HTTP_GET, handleState);
    // Réglages simples : une valeur entière validée puis appliquée
    server.on("/animation", []() {
        applyIntArg("id", 0, ANIM_COUNT - 1, [](long v) { setGarlandAnimation(static_cast<GarlandAnimation>(v)); refreshDisplay(); }, "Animation changed");
    });
    server.on("/mode", []() {
        applyIntArg("id", 0, MODE_COUNT - 1, [](long v) { setGarlandMode(static_cast<GarlandMode>(v)); refreshDisplay(); }, "Mode changed");
    });
    server.on("/display_mode", []() {
        applyIntArg("id", 0, DISPLAY_MODE_COUNT - 1, [](long v) { setDisplayMode(static_cast<DisplayMode>(v)); refreshDisplay(); }, "Display mode updated");
    });
    // Les setters bornent eux-mêmes les durées : on accepte tout entier positif
    server.on("/auto_interval", []() {
        applyIntArg("ms", 0, LONG_MAX, [](long v) { setAutoAnimationIntervalMs(v); }, "Auto interval updated");
    });
    server.on("/motion_duration", []() {
        applyIntArg("ms", 0, LONG_MAX, [](long v) { setMotionTriggerDurationMs(v); }, "Motion duration updated");
    });
    server.on("/matrix_animation", []() {
        applyIntArg("id", 0, MATRIX_ANIM_COUNT - 1, [](long v) { setMatrix8x8Animation(static_cast<Matrix8x8Animation>(v)); refreshDisplay(); }, "Matrix animation changed");
    });
    server.on("/matrix_theme", []() {
        applyIntArg("id", 0, MATRIX_THEME_COUNT - 1, [](long v) { setMatrix8x8Theme(static_cast<MatrixTheme>(v)); refreshDisplay(); }, "Matrix theme changed");
    });
    // Éditeur d'animations perso
    server.on("/matrix", handleMatrixPage);
    server.on("/api/anims", HTTP_GET, handleAnimList);
    server.on("/api/anim", HTTP_GET, handleAnimGet);
    server.on("/api/anim", HTTP_POST, handleAnimSave);
    server.on("/api/anim_delete", handleAnimDelete);
    server.on("/api/anim_play", handleAnimPlay);
    server.on("/api/preview", handleAnimPreview);
    server.on("/api/preview_stop", handleAnimPreviewStop);
    server.on("/matrix_brightness", []() {
        applyIntArg("value", 0, 255, [](long v) { setMatrix8x8Brightness(static_cast<uint8_t>(v)); }, "Matrix brightness changed");
    });
    server.on("/matrix_interval", []() {
        applyIntArg("ms", 0, LONG_MAX, [](long v) { setMatrix8x8AnimationIntervalMs(v); }, "Matrix animation interval updated");
    });
    
    // Routes pour le nom d'appareil
    server.on("/device_name", HTTP_GET, handleGetDeviceName);
    server.on("/device_name", HTTP_POST, handleSetDeviceName);

    // Routes OTA
    server.on("/update", HTTP_GET, handleOTAPage);
    server.on("/update", HTTP_POST, handleOTAUploadComplete, handleOTAUpload);

    server.onNotFound(handleNotFound);
    server.begin();
    LOG_PRINTLN("Web server started at http://" + WiFi.localIP().toString());
    LOG_PRINTF("Accessible via mDNS: http://%s.local\n", getDeviceName());
}

void handleWebClient() {
    server.handleClient();
}
