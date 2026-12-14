/**
 * @file matrix8x8_internal.h
 * @brief Interface privée entre matrix8x8_control.cpp (état, persistance, ordonnancement)
 *        et matrix8x8_animations.cpp (rendu de chaque animation).
 *
 * Ne pas inclure depuis le reste du projet : l'API publique est matrix8x8_control.h.
 */
#ifndef MATRIX8X8_INTERNAL_H
#define MATRIX8X8_INTERNAL_H

#include <Adafruit_NeoPixel.h>
#include "matrix8x8_control.h"

namespace m8x8 {

/// Matrice NeoPixel 8x8 (définie dans matrix8x8_control.cpp)
extern Adafruit_NeoPixel matrix;

/// État partagé par les animations (remis à zéro à chaque changement d'animation)
extern unsigned long animationStartTime;  ///< millis() au démarrage de l'animation courante
extern uint8_t animationPhase;            ///< Phase / étape générique
extern int8_t animationPosition;          ///< Position générique (curseur, hauteur...)
extern uint8_t animationCounter;          ///< Compteur générique

/// Fonction de rendu d'une image d'animation
using AnimationFn = void (*)();

/// Nom affiché + fonction de rendu d'une animation
struct AnimationInfo {
    const char* name;
    AnimationFn run;  ///< nul pour OFF et AUTO
    MatrixTheme theme; ///< groupe joué par le mode Auto (ignoré pour OFF et AUTO)
};

/// Table indexée par Matrix8x8Animation (définie dans matrix8x8_control.cpp)
extern const AnimationInfo ANIMATIONS[MATRIX_ANIM_COUNT];

// --- Aides de dessin (matrice 8x8 câblée en lignes de gauche à droite : index = y * 8 + x) ---

/**
 * @brief Convert X,Y coordinates to pixel index
 * @param x X coordinate (0-7)
 * @param y Y coordinate (0-7)
 * @return Pixel index for NeoPixel array
 *
 * Uses linear wiring pattern:
 * All rows: 0->7 (left to right)
 * Row 0: 0-7
 * Row 1: 8-15
 * Row 2: 16-23
 * Row 3: 24-31
 * Row 4: 32-39
 * Row 5: 40-47
 * Row 6: 48-55
 * Row 7: 56-63
 */
inline uint16_t xy(uint8_t x, uint8_t y) {
    if (x >= 8 || y >= 8) return 0;
    return y * 8 + x;  // Linear: all rows left to right
}

/**
 * @brief Set a pixel at X,Y coordinates
 */
inline void setPixel(uint8_t x, uint8_t y, uint32_t color) {
    if (x < 8 && y < 8) {
        matrix.setPixelColor(xy(x, y), color);
    }
}

/**
 * @brief Get a pixel color at X,Y coordinates
 */
inline uint32_t getPixel(uint8_t x, uint8_t y) {
    if (x < 8 && y < 8) {
        return matrix.getPixelColor(xy(x, y));
    }
    return 0;
}

/**
 * @brief Clear all pixels
 */
inline void clearMatrix() {
    matrix.clear();
}

/**
 * @brief Dim a color by a factor
 */
inline uint32_t dimColor(uint32_t color, uint8_t factor) {
    uint8_t r = (color >> 16) & 0xFF;
    uint8_t g = (color >> 8) & 0xFF;
    uint8_t b = color & 0xFF;

    r = (r * factor) / 255;
    g = (g * factor) / 255;
    b = (b * factor) / 255;

    return matrix.Color(r, g, b);
}

// --- Fonctions de rendu (matrix8x8_animations.cpp) ---

void animateStar();
void animateMeteor();
void animateShootingStar();
void animateSanta();
void animateTree();
void animateBell();
void animateSnow();
void animateGift();
void animateCandle();
void animateSnowflake();
void animateCandyCane();
void animateWreath();
void animateStocking();
void animateReindeer();
void animateGingerbread();
void animateHotCocoa();
void animateFireplace();
void animateNorthernLights();
void animatePresents();
void animateFireworks();
void animateChampagne();
void animateCountdown();
void animateConfetti();
void animateClock();
void animatePartyPopper();
void animateDiscoBall();
void animateEasterEgg();
void animateBunny();
void animateChick();
void animateFlowers();
void animateRainbowWave();
void animateSparkleRain();
void animatePlasma();
void animateMatrixRain();
void animateSpiral();
void animateHeart();
void animateStarsField();
void animateCampfire();
void animateRadar();

// --- Animations personnalisées (matrix_custom.cpp) ---

void animateCustom();

}  // namespace m8x8

#endif // MATRIX8X8_INTERNAL_H
