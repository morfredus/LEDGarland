/**
 * @file matrix8x8_control.h
 * @brief Control for 8x8 NeoPixel WS2812B-64 matrix with festive animations
 *
 * Module for managing animations on an 8x8 NeoPixel matrix.
 * Features 30 festive holiday-themed animations for Christmas, New Year, and Easter.
 */

#ifndef MATRIX8X8_CONTROL_H
#define MATRIX8X8_CONTROL_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "board_config.h"
#include "config.h"

// =============================================================================
// CONSTANTS
// =============================================================================

inline constexpr const char* NVS_NAMESPACE_MATRIX = "matrix8x8";  ///< NVS namespace for matrix persistence

/**
 * @enum Matrix8x8Animation
 * @brief Available animations for 8x8 NeoPixel matrix
 */
enum Matrix8x8Animation {
    MATRIX_ANIM_OFF = 0,        ///< Matrix off
    // Original animations
    MATRIX_ANIM_STAR,           ///< Twinkling star
    MATRIX_ANIM_METEOR,         ///< Meteor shower
    MATRIX_ANIM_SHOOTING_STAR,  ///< Shooting star
    MATRIX_ANIM_SANTA,          ///< Santa Claus silhouette
    MATRIX_ANIM_TREE,           ///< Christmas tree
    MATRIX_ANIM_BELL,           ///< Ringing bell
    MATRIX_ANIM_SNOW,           ///< Falling snow
    MATRIX_ANIM_GIFT,           ///< Gift box
    MATRIX_ANIM_CANDLE,         ///< Flickering candle
    MATRIX_ANIM_SNOWFLAKE,      ///< Rotating snowflake
    // Christmas animations
    MATRIX_ANIM_CANDY_CANE,     ///< Candy cane with rotating stripes
    MATRIX_ANIM_WREATH,         ///< Christmas wreath with bow
    MATRIX_ANIM_STOCKING,       ///< Hanging stockings
    MATRIX_ANIM_REINDEER,       ///< Reindeer silhouette
    MATRIX_ANIM_GINGERBREAD,    ///< Gingerbread man
    MATRIX_ANIM_HOT_COCOA,      ///< Steaming hot cocoa
    MATRIX_ANIM_FIREPLACE,      ///< Flickering fireplace
    MATRIX_ANIM_NORTHERN_LIGHTS,///< Aurora borealis effect
    MATRIX_ANIM_PRESENTS,       ///< Stack of presents
    // New Year animations
    MATRIX_ANIM_FIREWORKS,      ///< Fireworks bursts
    MATRIX_ANIM_CHAMPAGNE,      ///< Rising champagne bubbles
    MATRIX_ANIM_COUNTDOWN,      ///< Countdown 3-2-1
    MATRIX_ANIM_CONFETTI,       ///< Falling confetti
    MATRIX_ANIM_CLOCK,          ///< Midnight clock
    MATRIX_ANIM_PARTY_POPPER,   ///< Party popper explosion
    MATRIX_ANIM_DISCO_BALL,     ///< Rotating disco ball
    // Easter animations
    MATRIX_ANIM_EASTER_EGG,     ///< Decorated Easter egg
    MATRIX_ANIM_BUNNY,          ///< Hopping bunny
    MATRIX_ANIM_CHICK,          ///< Hatching chick
    MATRIX_ANIM_FLOWERS,        ///< Spring flowers blooming
    // Abstract/Modern animations
    MATRIX_ANIM_RAINBOW_WAVE,   ///< Rainbow wave
    MATRIX_ANIM_SPARKLE_RAIN,   ///< Sparkling rain
    MATRIX_ANIM_PLASMA,         ///< Plasma effect
    MATRIX_ANIM_MATRIX_RAIN,    ///< Digital matrix rain
    MATRIX_ANIM_SPIRAL,         ///< Rotating spiral
    MATRIX_ANIM_HEART,          ///< Pulsing heart
    MATRIX_ANIM_STARS_FIELD,    ///< Twinkling stars field
    MATRIX_ANIM_CAMPFIRE,       ///< Realistic campfire with heat propagation
    MATRIX_ANIM_RADAR,          ///< Military green radar sweep with blips
    MATRIX_ANIM_AUTO,           ///< Automatic mode (cycles through all animations)
    MATRIX_ANIM_CUSTOM,         ///< Plays the selected custom animation (see matrix_custom.h); placed after AUTO so saved ids stay valid
    MATRIX_ANIM_COUNT           ///< Total number of animations
};

/**
 * @enum MatrixTheme
 * @brief Group of animations played by Auto mode (set with setMatrix8x8Theme())
 */
enum MatrixTheme {
    MATRIX_THEME_ALL = 0,    ///< Every animation
    MATRIX_THEME_CHRISTMAS,  ///< Christmas (Star ... Snowflake, Candy Cane ... Presents)
    MATRIX_THEME_PARTY,      ///< New Year / party (Fireworks ... Disco Ball)
    MATRIX_THEME_EASTER,     ///< Easter (Easter Egg ... Flowers)
    MATRIX_THEME_MODERN,     ///< Abstract / modern (Rainbow Wave ... Radar)
    MATRIX_THEME_CUSTOM,     ///< User-made animations (falls back to ALL when there are none)
    MATRIX_THEME_COUNT       ///< Total number of themes
};

// =============================================================================
// FUNCTION PROTOTYPES
// =============================================================================

/**
 * @brief Initialize the 8x8 NeoPixel matrix
 *
 * Configures GPIO pin and starts the NeoPixel library.
 * Loads saved settings from NVS and starts the sparkling star animation.
 */
void setupMatrix8x8();

/**
 * @brief Main update loop for matrix animations
 *
 * Must be called regularly in loop() to update the current animation.
 */
void updateMatrix8x8();

/**
 * @brief Set the current matrix animation
 * @param animation The animation to display
 */
void setMatrix8x8Animation(Matrix8x8Animation animation);

/**
 * @brief Get the current matrix animation
 * @return Current animation ID
 */
Matrix8x8Animation getMatrix8x8Animation();

/**
 * @brief Get the name of the current animation
 * @return Animation name string
 */
const char* getMatrix8x8AnimationName();

/**
 * @brief Get animation name by ID
 * @param id Animation ID (0..MATRIX_ANIM_COUNT-1)
 * @return Animation name or "?" if out of bounds
 */
const char* getMatrix8x8AnimationNameById(int id);

/**
 * @brief Cycle to the next animation
 */
void nextMatrix8x8Animation();

/**
 * @brief Turn off the matrix completely
 */
void matrix8x8Off();

/**
 * @brief Set matrix brightness
 * @param brightness Brightness value (0-255)
 */
void setMatrix8x8Brightness(uint8_t brightness);

/**
 * @brief Get current matrix brightness
 * @return Current brightness (0-255)
 */
uint8_t getMatrix8x8Brightness();

/**
 * @brief Get animation interval for matrix (AUTO mode)
 * @return Interval in milliseconds
 */
unsigned long getMatrix8x8AnimationIntervalMs();

/**
 * @brief Set animation interval for matrix (AUTO mode)
 * @param ms Interval in milliseconds
 */
void setMatrix8x8AnimationIntervalMs(unsigned long ms);

/**
 * @brief Load matrix settings from NVS
 */
void loadMatrix8x8Settings();

/**
 * @brief Save matrix settings to NVS
 */
void saveMatrix8x8Settings();

/**
 * @brief Check if matrix animation is active
 * @return true if animation is running (not OFF)
 */
bool isMatrix8x8Active();

/**
 * @brief Get the active matrix animation
 * @return Current active animation ID
 */
Matrix8x8Animation getActiveMatrix8x8Animation();

/**
 * @brief Select the animation group used by Auto mode, persist it and start Auto mode
 * @param theme MATRIX_THEME_ALL plays everything; out-of-range values are ignored
 */
void setMatrix8x8Theme(MatrixTheme theme);

/** @return Theme currently used by Auto mode */
MatrixTheme getMatrix8x8Theme();

/**
 * @brief Play a custom animation (created in the web editor) continuously
 * @return false if `id` does not exist
 */
bool playMatrix8x8Custom(uint8_t id);

/**
 * @brief Delete a custom animation, switching away from it if it was playing
 * @return false if `id` does not exist
 */
bool deleteMatrix8x8Custom(uint8_t id);

/** @return Display name of a theme ("?" if id is out of range) */
const char* getMatrix8x8ThemeNameById(int id);

#endif // MATRIX8X8_CONTROL_H
