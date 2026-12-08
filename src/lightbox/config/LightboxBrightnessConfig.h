// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include <array>
#include <cstdint>

// Equivalent brightness settings on the 0–255 output scale.
inline constexpr uint8_t LIGHTBOX_GROUND_CENTRE_BRIGHTNESS = 100;
inline constexpr uint8_t LIGHTBOX_GROUND_CORNER_BRIGHTNESS = 20;
inline constexpr uint8_t LIGHTBOX_GROUND_EDGE_BRIGHTNESS = 10;

struct LightboxGroundCentreBrightnessOverride {
    uint16_t frameIndex; // Zero-based physical frame.
    uint8_t brightness;
};

inline constexpr std::array LIGHTBOX_GROUND_CENTRE_BRIGHTNESS_OVERRIDES{
    LightboxGroundCentreBrightnessOverride{2, 120}, // Frame 3.
};

constexpr uint8_t lightboxGroundCentreBrightness(uint16_t frameIndex) {
    for (const auto &entry : LIGHTBOX_GROUND_CENTRE_BRIGHTNESS_OVERRIDES) {
        if (entry.frameIndex == frameIndex) return entry.brightness;
    }
    return LIGHTBOX_GROUND_CENTRE_BRIGHTNESS;
}

inline constexpr uint8_t LIGHTBOX_GROUND_MAX_BRIGHTNESS = [] {
    uint8_t highest = LIGHTBOX_GROUND_CENTRE_BRIGHTNESS;
    for (const auto value : std::array<uint8_t, 2>{LIGHTBOX_GROUND_CORNER_BRIGHTNESS,
                                                 LIGHTBOX_GROUND_EDGE_BRIGHTNESS}) {
        if (value > highest) highest = value;
    }
    for (const auto &entry : LIGHTBOX_GROUND_CENTRE_BRIGHTNESS_OVERRIDES) {
        if (entry.brightness > highest) highest = entry.brightness;
    }
    return highest;
}();
// Master Sky output switch; retain its calibrated levels for re-enabling.
inline constexpr bool LIGHTBOX_SKY_ENABLED = true;
inline constexpr uint8_t LIGHTBOX_SKY_BRIGHTNESS = 5;
// Uniform Sky and extensions: the outer edges follow the core without tapering.
inline constexpr uint8_t LIGHTBOX_SKY_EDGE_BRIGHTNESS = LIGHTBOX_SKY_BRIGHTNESS;
inline constexpr uint8_t LIGHTBOX_STARS_BRIGHTNESS = 100;

// Multiplicative overlays attenuate from this shared output ceiling.
inline constexpr uint8_t LIGHTBOX_OUTPUT_BRIGHTNESS = [] {
    uint8_t highest = 0;
    for (const auto value : std::array<uint8_t, 6>{LIGHTBOX_GROUND_MAX_BRIGHTNESS,
             LIGHTBOX_GROUND_CORNER_BRIGHTNESS, LIGHTBOX_GROUND_EDGE_BRIGHTNESS, LIGHTBOX_SKY_BRIGHTNESS,
             LIGHTBOX_SKY_EDGE_BRIGHTNESS, LIGHTBOX_STARS_BRIGHTNESS}) {
        if (value > highest) highest = value;
    }
    return highest;
}();

constexpr uint8_t lightboxBrightnessMask(uint8_t brightness) {
    if (LIGHTBOX_OUTPUT_BRIGHTNESS == 0) return 0;
    const auto bounded = brightness > LIGHTBOX_OUTPUT_BRIGHTNESS ? LIGHTBOX_OUTPUT_BRIGHTNESS : brightness;
    return (uint32_t(bounded) * 255 + LIGHTBOX_OUTPUT_BRIGHTNESS / 2) / LIGHTBOX_OUTPUT_BRIGHTNESS;
}
