// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_LAYOUT_CONFIG_H
#define LIGHTBOX_LAYOUT_CONFIG_H

#include <array>
#include "engine/displayspec/config/LayoutConfig.h"

using namespace LEDSegments;

enum class LightboxRegion : uint8_t { GROUND, SKY };

// Measured counts in strip order: backmost frame first, frontmost last.
// Totals and offsets follow automatically when individual frame counts change.
inline constexpr std::array<uint16_t, 6> LIGHTBOX_FRAME_LED_COUNTS = {
    35, 36, 36, 38, 40, 41
};

enum class LightboxGroundMode : uint8_t {
    WHOLE,
    OFF,
    ENDS
};

struct LightboxGroundConfig {
    uint16_t frameIndex;
    LightboxGroundMode mode;
    uint16_t startCount;
    uint16_t endCount;
};

// ENDS uses the start group followed by the end group, both in strip order.
// WHOLE retains native strip order; OFF leaves the physical frame dark.
// Physical frame indices are explicit so commenting out a frame keeps the
// remaining frames at their original strip offsets. Frame indices are zero-based.
inline constexpr std::array LIGHTBOX_GROUND_FRAMES = {
    // LightboxGroundConfig{0, LightboxGroundMode::WHOLE, 0, 0}, // Frame 1 belongs to Stars.
    // LightboxGroundConfig{1, LightboxGroundMode::OFF, 0, 0}, // Frame 2 disabled.
    LightboxGroundConfig{2, LightboxGroundMode::ENDS, 12, 9},
    LightboxGroundConfig{3, LightboxGroundMode::ENDS, 11, 10},
    LightboxGroundConfig{4, LightboxGroundMode::ENDS, 13, 11},
    LightboxGroundConfig{5, LightboxGroundMode::ENDS, 12, 11}
};

struct LightboxSkyConfig {
    uint16_t frameIndex;
    uint16_t startPixel;
};

// Core top-of-frame windows, in native strip order. Each start is a zero-based
// offset within its physical frame. Sky extends from this core to the Ground ends.
inline constexpr uint16_t LIGHTBOX_SKY_LENGTH = 10;
// Showing or hiding the shoulders preserves the layout coordinates used by 2D noise.
inline constexpr bool LIGHTBOX_SKY_EXTENSIONS_VISIBLE = true;
inline constexpr std::array LIGHTBOX_SKY_FRAMES = {
    // LightboxSkyConfig{0, 13}, // Frame 1 belongs to Stars.
    // LightboxSkyConfig{1, 14}, // Frame 2 disabled.
    LightboxSkyConfig{2, 15},
    LightboxSkyConfig{3, 15},
    LightboxSkyConfig{4, 16},
    LightboxSkyConfig{5, 16}
};

enum LightboxLayout {
    LIGHTBOX_LEDS_IN_FRAME,
    LIGHTBOX_FRAMES_IN_BOX,
    LIGHTBOX_GROUND,
    LIGHTBOX_SKY
};

inline const std::set<uint16_t> lightboxLayoutIds = {
    LIGHTBOX_LEDS_IN_FRAME,
    LIGHTBOX_FRAMES_IN_BOX,
    LIGHTBOX_GROUND,
    LIGHTBOX_SKY
};

inline const std::map<uint16_t, String> lightboxLayoutNames = {
    {LIGHTBOX_LEDS_IN_FRAME, "LIGHTBOX_LEDS_IN_FRAME"},
    {LIGHTBOX_FRAMES_IN_BOX, "LIGHTBOX_FRAMES_IN_BOX"},
    {LIGHTBOX_GROUND, "LIGHTBOX_GROUND"},
    {LIGHTBOX_SKY, "LIGHTBOX_SKY"}
};

inline uint16_t lightboxLayoutForRegion(LightboxRegion region) {
    switch (region) {
        case LightboxRegion::SKY: return LIGHTBOX_SKY;
        case LightboxRegion::GROUND: default: return LIGHTBOX_GROUND;
    }
}

static LayoutSelector makeLightboxLayoutSelector(LightboxRegion region) {
    const uint16_t layout = lightboxLayoutForRegion(region);
    return [layout](RenderableType type) -> WeightedLayouts {
        if (type == RenderableType::EFFECT || type == RenderableType::OVERLAY) {
            return {{layout, 1}};
        }
        return {{LIGHTBOX_LEDS_IN_FRAME, 1}};
    };
}

#endif // LIGHTBOX_LAYOUT_CONFIG_H
