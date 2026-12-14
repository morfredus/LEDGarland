/**
 * @file matrix_custom.cpp
 * @brief Voir matrix_custom.h
 */
#include "matrix_custom.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include "config.h"
#include "matrix8x8_internal.h"

namespace {

constexpr const char* DIR = "/anims";
constexpr uint8_t PIXELS = 64;

/// Animation chargée en RAM pour la lecture
struct Loaded {
    uint8_t colorCount = 0;
    uint32_t colors[CUSTOM_MAX_COLORS] = {};
    uint8_t frameCount = 0;
    uint16_t durations[CUSTOM_MAX_FRAMES] = {};
    uint8_t pixels[CUSTOM_MAX_FRAMES][PIXELS] = {};
};

/// Index léger pour lister sans relire les fichiers
struct Entry {
    bool used = false;
    char name[CUSTOM_NAME_MAX + 1] = "";
    uint8_t frames = 0;
};

Entry entries[CUSTOM_MAX_ANIMATIONS];
Loaded player;
int selected = -1;
uint8_t frameIdx = 0;
unsigned long frameStart = 0;
bool mounted = false;

/// Image en cours d'édition, affichée en direct
struct Preview {
    uint32_t colors[CUSTOM_MAX_COLORS] = {};
    uint8_t pixels[PIXELS] = {};
    unsigned long until = 0;  // millis() jusqu'auquel l'aperçu reste actif
    bool active = false;
} preview;

String pathFor(uint8_t id) { return String(DIR) + "/" + id + ".json"; }

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/** "#rrggbb" -> 0xRRGGBB, ou -1 si invalide */
long parseColor(const char* s) {
    if (!s || s[0] != '#' || strlen(s) != 7) return -1;
    long v = 0;
    for (int i = 1; i < 7; i++) {
        int h = hexValue(s[i]);
        if (h < 0) return -1;
        v = v * 16 + h;
    }
    return v;
}

/** Valide `doc` et remplit `out` (palette, images). @return nullptr si OK, sinon le message d'erreur. */
const char* validate(JsonDocument& doc, Loaded& out) {
    const char* name = doc["name"] | "";
    const size_t nameLen = strlen(name);
    if (nameLen == 0 || nameLen > CUSTOM_NAME_MAX) return "Nom : 1 à 20 caractères";

    JsonArray palette = doc["palette"];
    if (palette.isNull() || palette.size() < 2 || palette.size() > CUSTOM_MAX_COLORS) return "Palette : 2 à 16 couleurs";
    out.colorCount = 0;
    for (JsonVariant c : palette) {
        long v = parseColor(c.as<const char*>());
        if (v < 0) return "Couleur invalide (attendu #rrggbb)";
        out.colors[out.colorCount++] = (uint32_t)v;
    }

    JsonArray frames = doc["frames"];
    if (frames.isNull() || frames.size() < 1 || frames.size() > CUSTOM_MAX_FRAMES) return "Images : 1 à 32";
    out.frameCount = 0;
    for (JsonObject f : frames) {
        const int ms = f["ms"] | 0;
        if (ms < CUSTOM_MIN_FRAME_MS || ms > CUSTOM_MAX_FRAME_MS) return "Durée d'image : 40 à 10000 ms";
        const char* px = f["px"] | "";
        if (strlen(px) != PIXELS) return "Chaque image doit avoir 64 pixels";
        for (uint8_t i = 0; i < PIXELS; i++) {
            const int h = hexValue(px[i]);
            if (h < 0 || h >= out.colorCount) return "Pixel hors palette";
            out.pixels[out.frameCount][i] = (uint8_t)h;
        }
        out.durations[out.frameCount++] = (uint16_t)ms;
    }
    return nullptr;
}

void indexFile(uint8_t id) {
    entries[id] = Entry();
    File f = LittleFS.open(pathFor(id), "r");
    if (!f) return;
    JsonDocument doc;
    if (deserializeJson(doc, f)) return;
    entries[id].used = true;
    strlcpy(entries[id].name, doc["name"] | "?", sizeof(entries[id].name));
    entries[id].frames = doc["frames"].size();
}

}  // namespace

bool customBegin() {
    mounted = LittleFS.begin(true);  // true : formate au premier démarrage
    if (!mounted) {
        LOG_PRINTLN("✗ LittleFS indisponible : animations perso désactivées");
        return false;
    }
    LittleFS.mkdir(DIR);
    for (uint8_t id = 0; id < CUSTOM_MAX_ANIMATIONS; id++) indexFile(id);
    LOG_PRINTF("✓ LittleFS monté : %u animation(s) perso\n", customCount());
    return true;
}

uint8_t customCount() {
    uint8_t n = 0;
    for (const Entry& e : entries) n += e.used;
    return n;
}

bool customExists(uint8_t id) { return id < CUSTOM_MAX_ANIMATIONS && entries[id].used; }

const char* customName(uint8_t id) { return customExists(id) ? entries[id].name : ""; }

String customListJson() {
    JsonDocument doc;
    JsonArray list = doc.to<JsonArray>();
    for (uint8_t id = 0; id < CUSTOM_MAX_ANIMATIONS; id++) {
        if (!entries[id].used) continue;
        JsonObject o = list.add<JsonObject>();
        o["id"] = id;
        o["name"] = entries[id].name;
        o["frames"] = entries[id].frames;
    }
    String out;
    serializeJson(doc, out);
    return out;
}

bool customRead(uint8_t id, String& json) {
    if (!customExists(id)) return false;
    File f = LittleFS.open(pathFor(id), "r");
    if (!f) return false;
    json = f.readString();
    return true;
}

const char* customSave(int id, const char* json, uint8_t& savedId) {
    if (!mounted) return "Stockage indisponible";
    if (!json || strlen(json) > CUSTOM_MAX_JSON_BYTES) return "Animation trop volumineuse";

    JsonDocument doc;
    if (deserializeJson(doc, json)) return "JSON invalide";
    static Loaded scratch;  // statique : 2 Ko, évite la pile de la boucle principale
    if (const char* err = validate(doc, scratch)) return err;

    if (id < 0) {
        for (uint8_t i = 0; i < CUSTOM_MAX_ANIMATIONS; i++) {
            if (!entries[i].used) { id = i; break; }
        }
        if (id < 0) return "Limite de 16 animations atteinte";
    } else if (id >= CUSTOM_MAX_ANIMATIONS) {
        return "Emplacement invalide";
    }

    // Réécrit un JSON normalisé : seuls les champs connus sont conservés
    JsonDocument clean;
    clean["name"] = doc["name"].as<const char*>();
    JsonArray pal = clean["palette"].to<JsonArray>();
    for (uint8_t c = 0; c < scratch.colorCount; c++) {
        char buf[8];
        snprintf(buf, sizeof(buf), "#%06x", (unsigned)scratch.colors[c]);
        pal.add(buf);
    }
    JsonArray frames = clean["frames"].to<JsonArray>();
    for (uint8_t f = 0; f < scratch.frameCount; f++) {
        JsonObject o = frames.add<JsonObject>();
        o["ms"] = scratch.durations[f];
        char px[PIXELS + 1];
        for (uint8_t i = 0; i < PIXELS; i++) px[i] = "0123456789abcdef"[scratch.pixels[f][i]];
        px[PIXELS] = '\0';
        o["px"] = px;
    }

    File f = LittleFS.open(pathFor((uint8_t)id), "w");
    if (!f) return "Écriture impossible";
    const size_t written = serializeJson(clean, f);
    f.close();
    if (written == 0) {
        LittleFS.remove(pathFor((uint8_t)id));
        return "Espace flash insuffisant";
    }

    savedId = (uint8_t)id;
    indexFile(savedId);
    if (selected == id) customSelect(savedId);  // recharge la version modifiée
    LOG_PRINTF("[CUSTOM] Saved #%u (%s)\n", savedId, entries[savedId].name);
    return nullptr;
}

bool customDelete(uint8_t id) {
    if (!customExists(id)) return false;
    LittleFS.remove(pathFor(id));
    entries[id] = Entry();
    if (selected == id) selected = -1;
    LOG_PRINTF("[CUSTOM] Deleted #%u\n", id);
    return true;
}

bool customSelect(uint8_t id) {
    if (!customExists(id)) return false;
    File f = LittleFS.open(pathFor(id), "r");
    JsonDocument doc;
    if (!f || deserializeJson(doc, f) || validate(doc, player)) return false;
    selected = id;
    frameIdx = 0;
    frameStart = millis();
    return true;
}

int customSelected() { return selected; }

int customNextId(int fromId) {
    for (uint8_t i = 1; i <= CUSTOM_MAX_ANIMATIONS; i++) {
        const uint8_t id = (uint8_t)((fromId + i + CUSTOM_MAX_ANIMATIONS) % CUSTOM_MAX_ANIMATIONS);
        if (entries[id].used) return id;
    }
    return -1;
}

const char* customPreview(const char* json) {
    if (!json || strlen(json) > 512) return "Aperçu trop volumineux";
    JsonDocument doc;
    if (deserializeJson(doc, json)) return "JSON invalide";

    JsonArray palette = doc["palette"];
    if (palette.isNull() || palette.size() < 1 || palette.size() > CUSTOM_MAX_COLORS) return "Palette : 1 à 16 couleurs";
    uint8_t n = 0;
    for (JsonVariant c : palette) {
        const long v = parseColor(c.as<const char*>());
        if (v < 0) return "Couleur invalide (attendu #rrggbb)";
        preview.colors[n++] = (uint32_t)v;
    }
    const char* px = doc["px"] | "";
    if (strlen(px) != PIXELS) return "L'image doit avoir 64 pixels";
    for (uint8_t i = 0; i < PIXELS; i++) {
        const int h = hexValue(px[i]);
        if (h < 0 || h >= n) return "Pixel hors palette";
        preview.pixels[i] = (uint8_t)h;
    }
    preview.until = millis() + CUSTOM_PREVIEW_TIMEOUT_MS;
    preview.active = true;
    return nullptr;
}

void customPreviewStop() {
    if (!preview.active) return;
    preview.active = false;
    m8x8::clearMatrix();  // pas de pixels résiduels : l'animation normale redessine tout
    m8x8::matrix.show();
}

bool customPreviewRender() {
    if (!preview.active) return false;
    if ((long)(millis() - preview.until) >= 0) {  // délai dépassé : l'éditeur est fermé ou déconnecté
        customPreviewStop();
        return false;
    }
    for (uint8_t i = 0; i < PIXELS; i++) m8x8::matrix.setPixelColor(i, preview.colors[preview.pixels[i]]);
    m8x8::matrix.show();
    return true;
}

namespace m8x8 {

/** Rendu de l'animation perso chargée : avance d'image selon sa durée, puis redessine. */
void animateCustom() {
    if (selected < 0) {
        clearMatrix();
        matrix.show();
        return;
    }
    if (millis() - frameStart >= player.durations[frameIdx]) {
        frameIdx = (frameIdx + 1) % player.frameCount;
        frameStart = millis();
    }
    for (uint8_t i = 0; i < PIXELS; i++) {
        matrix.setPixelColor(i, player.colors[player.pixels[frameIdx][i]]);
    }
    matrix.show();
}

}  // namespace m8x8
