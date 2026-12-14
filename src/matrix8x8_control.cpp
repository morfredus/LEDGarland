/**
 * @file matrix8x8_control.cpp
 * @brief Implementation of 8x8 NeoPixel matrix control with festive animations
 */

#include "matrix8x8_control.h"
#include "garland_control.h"
#include "nvs_store.h"
#include "matrix8x8_internal.h"
#include "matrix_custom.h"

// =============================================================================
// GLOBAL VARIABLES
// =============================================================================

namespace m8x8 {
Adafruit_NeoPixel matrix(MATRIX8X8_NUMPIXELS, MATRIX8X8_PIN, NEO_GRB + NEO_KHZ800);
unsigned long animationStartTime = 0;
uint8_t animationPhase = 0;
int8_t animationPosition = 0;
uint8_t animationCounter = 0;

/** Table indexée par Matrix8x8Animation : nom affiché, fonction de rendu (nul pour OFF et AUTO), thème. */
const AnimationInfo ANIMATIONS[] = {
    {"Off", nullptr, MATRIX_THEME_ALL},
    {"Star", animateStar, MATRIX_THEME_CHRISTMAS},
    {"Meteor", animateMeteor, MATRIX_THEME_CHRISTMAS},
    {"Shooting Star", animateShootingStar, MATRIX_THEME_CHRISTMAS},
    {"Santa", animateSanta, MATRIX_THEME_CHRISTMAS},
    {"Tree", animateTree, MATRIX_THEME_CHRISTMAS},
    {"Bell", animateBell, MATRIX_THEME_CHRISTMAS},
    {"Snow", animateSnow, MATRIX_THEME_CHRISTMAS},
    {"Gift", animateGift, MATRIX_THEME_CHRISTMAS},
    {"Candle", animateCandle, MATRIX_THEME_CHRISTMAS},
    {"Snowflake", animateSnowflake, MATRIX_THEME_CHRISTMAS},
    {"Candy Cane", animateCandyCane, MATRIX_THEME_CHRISTMAS},
    {"Wreath", animateWreath, MATRIX_THEME_CHRISTMAS},
    {"Stocking", animateStocking, MATRIX_THEME_CHRISTMAS},
    {"Reindeer", animateReindeer, MATRIX_THEME_CHRISTMAS},
    {"Gingerbread", animateGingerbread, MATRIX_THEME_CHRISTMAS},
    {"Hot Cocoa", animateHotCocoa, MATRIX_THEME_CHRISTMAS},
    {"Fireplace", animateFireplace, MATRIX_THEME_CHRISTMAS},
    {"Northern Lights", animateNorthernLights, MATRIX_THEME_CHRISTMAS},
    {"Presents", animatePresents, MATRIX_THEME_CHRISTMAS},
    {"Fireworks", animateFireworks, MATRIX_THEME_PARTY},
    {"Champagne", animateChampagne, MATRIX_THEME_PARTY},
    {"Countdown", animateCountdown, MATRIX_THEME_PARTY},
    {"Confetti", animateConfetti, MATRIX_THEME_PARTY},
    {"Clock", animateClock, MATRIX_THEME_PARTY},
    {"Party Popper", animatePartyPopper, MATRIX_THEME_PARTY},
    {"Disco Ball", animateDiscoBall, MATRIX_THEME_PARTY},
    {"Easter Egg", animateEasterEgg, MATRIX_THEME_EASTER},
    {"Bunny", animateBunny, MATRIX_THEME_EASTER},
    {"Chick", animateChick, MATRIX_THEME_EASTER},
    {"Flowers", animateFlowers, MATRIX_THEME_EASTER},
    {"Rainbow Wave", animateRainbowWave, MATRIX_THEME_MODERN},
    {"Sparkle Rain", animateSparkleRain, MATRIX_THEME_MODERN},
    {"Plasma", animatePlasma, MATRIX_THEME_MODERN},
    {"Matrix Rain", animateMatrixRain, MATRIX_THEME_MODERN},
    {"Spiral", animateSpiral, MATRIX_THEME_MODERN},
    {"Heart", animateHeart, MATRIX_THEME_MODERN},
    {"Stars Field", animateStarsField, MATRIX_THEME_MODERN},
    {"Campfire", animateCampfire, MATRIX_THEME_MODERN},
    {"Radar", animateRadar, MATRIX_THEME_MODERN},
    {"Auto", nullptr, MATRIX_THEME_ALL},
    {"Perso", animateCustom, MATRIX_THEME_CUSTOM},
};
const char* const THEME_NAMES[MATRIX_THEME_COUNT] = {"Toutes", "Noël", "Fête", "Pâques", "Moderne", "Perso"};

static_assert(sizeof(ANIMATIONS) / sizeof(ANIMATIONS[0]) == MATRIX_ANIM_COUNT,
              "ANIMATIONS doit avoir une entrée par valeur de Matrix8x8Animation");
}  // namespace m8x8

using namespace m8x8;

static Matrix8x8Animation currentAnimation = MATRIX_ANIM_STAR;  // Selected animation (for display/save)
static Matrix8x8Animation activeAnimation = MATRIX_ANIM_STAR;   // Currently executing animation
static unsigned long autoModeChangeTime = 0;  // Track last auto mode change
static MatrixTheme matrixTheme = MATRIX_THEME_ALL;  // Group of animations played by Auto mode
static uint8_t matrixBrightness = 128;  // Default brightness (50%)
static unsigned long matrixAnimationIntervalMs = DEFAULT_MATRIX_ANIM_INTERVAL;  // Matrix animation interval (independent from garland)
static bool matrixEnabled = true;
static bool autoModeActive = false;  // Flag to track if auto mode is active

static uint8_t savedCustomId = 255;  // Custom animation restored at boot (255 = none)

/** True when Auto should step through the user's own animations. */
static bool customThemeActive() {
    return matrixTheme == MATRIX_THEME_CUSTOM && customCount() > 0;
}

/** First real animation of the theme, searching from `from` (inclusive) and wrapping around; skips OFF and AUTO. */
static Matrix8x8Animation nextAnimationInTheme(uint8_t from) {
    const uint8_t realCount = MATRIX_ANIM_AUTO - 1;  // animations 1 .. AUTO-1
    // Custom theme without any custom animation behaves like "all"
    const bool all = matrixTheme == MATRIX_THEME_ALL || matrixTheme == MATRIX_THEME_CUSTOM;
    for (uint8_t i = 0; i < realCount; i++) {
        const uint8_t id = 1 + (from - 1 + i) % realCount;
        if (all || ANIMATIONS[id].theme == matrixTheme) {
            return static_cast<Matrix8x8Animation>(id);
        }
    }
    return MATRIX_ANIM_STAR;  // unreachable: every theme has animations
}

/** Animation Auto shows first (`first`) or next; with the custom theme it loads the next custom animation. */
static Matrix8x8Animation autoNext(bool first) {
    if (customThemeActive()) {
        customSelect(customNextId(first ? -1 : customSelected()));
        return MATRIX_ANIM_CUSTOM;
    }
    return nextAnimationInTheme(first ? 1 : activeAnimation + 1);
}

// =============================================================================
// NVS PERSISTENCE
// =============================================================================

void loadMatrix8x8Settings() {
    NvsStore nvs(NVS_NAMESPACE_MATRIX, NvsStore::ReadOnly);
    if (!nvs) {
        LOG_PRINTLN("⚠ NVS (matrix) not initialized or empty");
        return;
    }

    uint8_t value8 = 0;
    if (nvs.get("animation", value8) && value8 < MATRIX_ANIM_COUNT) {
        currentAnimation = static_cast<Matrix8x8Animation>(value8);
        LOG_PRINTF("[RESTORE] - Matrix - %s\n", ANIMATIONS[currentAnimation].name);
    }
    if (nvs.get("custom_id", value8)) savedCustomId = value8;
    if (nvs.get("theme", value8) && value8 < MATRIX_THEME_COUNT) {
        matrixTheme = static_cast<MatrixTheme>(value8);
        LOG_PRINTF("Matrix theme restored: %s\n", THEME_NAMES[matrixTheme]);
    }
    if (nvs.get("brightness", matrixBrightness)) {
        LOG_PRINTF("Matrix brightness restored: %d\n", matrixBrightness);
    }
    uint32_t interval = 0;
    if (nvs.get("anim_interval", interval)) {
        matrixAnimationIntervalMs = constrain(interval, MIN_ANIMATION_INTERVAL, MAX_ANIMATION_INTERVAL);
        LOG_PRINTF("Matrix animation interval restored: %lu ms\n", matrixAnimationIntervalMs);
    }
}

void saveMatrix8x8Settings() {
    NvsStore nvs(NVS_NAMESPACE_MATRIX, NvsStore::ReadWrite);
    if (!nvs) {
        LOG_PRINTLN("✗ Error: cannot open NVS (matrix)");
        return;
    }
    nvs.set("animation", static_cast<uint8_t>(currentAnimation));
    nvs.set("theme", static_cast<uint8_t>(matrixTheme));
    nvs.set("custom_id", static_cast<uint8_t>(customSelected() < 0 ? 255 : customSelected()));
    nvs.set("brightness", matrixBrightness);
    nvs.set("anim_interval", static_cast<uint32_t>(matrixAnimationIntervalMs));
    LOG_PRINTLN(nvs.commit() ? "✓ Matrix settings saved to NVS" : "✗ Error saving matrix settings");
}

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

void setupMatrix8x8() {
    LOG_PRINTLN("--- Initializing 8x8 NeoPixel matrix ---");

    // Initialize NeoPixel
    matrix.begin();
    matrix.show();  // Clear all pixels

    // Load custom animations and saved settings
    customBegin();
    loadMatrix8x8Settings();
    if (currentAnimation == MATRIX_ANIM_CUSTOM && !customSelect(savedCustomId)) currentAnimation = MATRIX_ANIM_STAR;

    // Apply loaded brightness
    matrix.setBrightness(matrixBrightness);

    // Initialize auto mode if needed (based on loaded animation)
    if (currentAnimation == MATRIX_ANIM_AUTO) {
        autoModeActive = true;
        activeAnimation = autoNext(true);
        autoModeChangeTime = millis();
        LOG_PRINTLN("Auto Mode enabled at startup");
    } else if (currentAnimation == MATRIX_ANIM_OFF) {
        matrixEnabled = false;
    } else {
        activeAnimation = currentAnimation;
    }

    // Start with selected animation
    animationStartTime = millis();

    LOG_PRINTF("✓ 8x8 Matrix initialized - Starting with: %s (brightness: %d)\n",
               ANIMATIONS[currentAnimation].name, matrixBrightness);
}

void updateMatrix8x8() {
    // Throttle to keep UI fluid and avoid saturating CPU
    static unsigned long lastMatrixUpdate = 0;
    unsigned long now = millis();
    if (now - lastMatrixUpdate < 15) {
        return;
    }
    lastMatrixUpdate = now;

    // Aperçu en direct de l'éditeur : prioritaire sur tout le reste, même matrice éteinte
    if (customPreviewRender()) {
        yield();
        return;
    }

    // Get current garland mode to determine matrix behavior
    GarlandMode mode = getGarlandMode();

    // In MODE_MOTION_TRIGGER, matrix follows garland state
    // In MODE_MOTION_MATRIX_INDEPENDENT and MODE_PERMANENT, matrix is independent
    bool matrixShouldBeOn = (currentAnimation != MATRIX_ANIM_OFF) && (currentAnimation != MATRIX_ANIM_AUTO || autoModeActive);

    if (mode == MODE_MOTION_TRIGGER) {
        // Matrix follows garland state in this mode
        // IMPORTANT: Don't use matrixEnabled here - it should turn back on automatically
        matrixShouldBeOn = matrixShouldBeOn && isGarlandEnabled();
    } else {
        // In other modes, respect the matrixEnabled flag
        matrixShouldBeOn = matrixShouldBeOn && matrixEnabled;
    }

    if (!matrixShouldBeOn) {
        // Clear matrix but DON'T set matrixEnabled = false
        // This allows matrix to turn back on when motion is detected
        clearMatrix();
        matrix.show();
        return;
    }

    // Auto mode: cycle through animations (excluding OFF and AUTO)
    // Uses matrix-specific interval (independent from garland auto mode)
    if (autoModeActive) {
        unsigned long elapsed = millis() - autoModeChangeTime;
        unsigned long interval = getMatrix8x8AnimationIntervalMs();  // Matrix-specific interval
        if (elapsed > interval) {
            // Next animation of the selected theme (wraps around)
            activeAnimation = autoNext(false);
            animationStartTime = millis();
            autoModeChangeTime = millis();
            LOG_PRINTF("[AUTO] - Matrix - %s (%lu ms)\n", ANIMATIONS[activeAnimation].name, interval);
        }
    }

    // Execute current animation (use activeAnimation in auto mode, currentAnimation otherwise)
    Matrix8x8Animation animToExecute = autoModeActive ? activeAnimation : currentAnimation;

    if (AnimationFn run = ANIMATIONS[animToExecute].run) run();

    yield();  // Allow other tasks to run
}

void setMatrix8x8Animation(Matrix8x8Animation animation) {
    // CUSTOM needs a loaded animation: take the first one, or ignore the request if there is none
    if (animation == MATRIX_ANIM_CUSTOM && customSelected() < 0 && !customSelect(customNextId(-1))) return;
    currentAnimation = animation;
    animationStartTime = millis();

    if (animation == MATRIX_ANIM_OFF) {
        matrixEnabled = false;
        autoModeActive = false;
        matrix8x8Off();
    } else if (animation == MATRIX_ANIM_AUTO) {
        // Enable auto mode
        autoModeActive = true;
        activeAnimation = autoNext(true);  // Start with first animation of the theme
        autoModeChangeTime = millis();
        matrixEnabled = true;
        LOG_PRINTF("[AUTO] - Matrix - %s (auto mode started)\n", ANIMATIONS[activeAnimation].name);
    } else {
        // Specific animation selected
        autoModeActive = false;
        activeAnimation = animation;
        matrixEnabled = true;
        // Force immediate display of first frame
        clearMatrix();
        matrix.show();
    }

    LOG_PRINTF("[CHANGE] - Matrix - %s\n", ANIMATIONS[animation].name);
    saveMatrix8x8Settings();
}

Matrix8x8Animation getMatrix8x8Animation() {
    return currentAnimation;
}

const char* getMatrix8x8AnimationName() {
    return getMatrix8x8AnimationNameById(currentAnimation);
}

const char* getMatrix8x8AnimationNameById(int id) {
    if (id < 0 || id >= MATRIX_ANIM_COUNT) return "?";
    if (id == MATRIX_ANIM_CUSTOM && customSelected() >= 0) return customName(customSelected());
    return ANIMATIONS[id].name;
}

void nextMatrix8x8Animation() {
    // Custom animations come after the built-in ones and are stepped through one by one
    if (currentAnimation == MATRIX_ANIM_CUSTOM) {
        const int next = customNextId(customSelected());
        if (next > customSelected()) {
            playMatrix8x8Custom(next);
        } else {
            setMatrix8x8Animation(MATRIX_ANIM_OFF);  // past the last one: wrap around
        }
        return;
    }
    uint8_t next = (uint8_t)currentAnimation + 1;
    if (next == MATRIX_ANIM_CUSTOM) {
        const int first = customNextId(-1);
        if (first >= 0) {
            playMatrix8x8Custom(first);
            return;
        }
        next = MATRIX_ANIM_COUNT;
    }
    if (next >= MATRIX_ANIM_COUNT) next = 0;
    setMatrix8x8Animation((Matrix8x8Animation)next);
}

bool playMatrix8x8Custom(uint8_t id) {
    if (!customSelect(id)) return false;
    setMatrix8x8Animation(MATRIX_ANIM_CUSTOM);
    return true;
}

bool deleteMatrix8x8Custom(uint8_t id) {
    if (!customDelete(id)) return false;
    // The playing animation disappeared: move on to another custom one, or to a built-in one
    if (currentAnimation == MATRIX_ANIM_CUSTOM && customSelected() < 0) {
        if (!playMatrix8x8Custom(customNextId(id))) setMatrix8x8Animation(MATRIX_ANIM_STAR);
    } else if (autoModeActive && customThemeActive() && customSelected() < 0) {
        setMatrix8x8Animation(MATRIX_ANIM_AUTO);  // restart Auto on what is left
    }
    return true;
}

void matrix8x8Off() {
    clearMatrix();
    matrix.show();
    matrixEnabled = false;
}

void setMatrix8x8Brightness(uint8_t brightness) {
    matrixBrightness = constrain(brightness, 0, 255);
    matrix.setBrightness(matrixBrightness);
    matrix.show();
    LOG_PRINTF("Matrix brightness set to: %d\n", matrixBrightness);
    saveMatrix8x8Settings();
}

uint8_t getMatrix8x8Brightness() {
    return matrixBrightness;
}

unsigned long getMatrix8x8AnimationIntervalMs() {
    return matrixAnimationIntervalMs;
}

void setMatrix8x8AnimationIntervalMs(unsigned long ms) {
    // Constrainer entre 5 secondes et 5 minutes
    matrixAnimationIntervalMs = constrain(ms, MIN_ANIMATION_INTERVAL, MAX_ANIMATION_INTERVAL);
    LOG_PRINTF("Matrix animation interval set to: %lu ms\n", matrixAnimationIntervalMs);
    saveMatrix8x8Settings();
}

bool isMatrix8x8Active() {
    return (currentAnimation != MATRIX_ANIM_OFF) && matrixEnabled;
}

Matrix8x8Animation getActiveMatrix8x8Animation() {
    return activeAnimation;
}

void setMatrix8x8Theme(MatrixTheme theme) {
    if (theme < 0 || theme >= MATRIX_THEME_COUNT) return;
    matrixTheme = theme;
    LOG_PRINTF("[CHANGE] - Matrix theme - %s\n", THEME_NAMES[theme]);
    setMatrix8x8Animation(MATRIX_ANIM_AUTO);  // restarts Auto on the new theme and saves
}

MatrixTheme getMatrix8x8Theme() {
    return matrixTheme;
}

const char* getMatrix8x8ThemeNameById(int id) {
    return (id >= 0 && id < MATRIX_THEME_COUNT) ? THEME_NAMES[id] : "?";
}
