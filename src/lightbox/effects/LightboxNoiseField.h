// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include <FastLED.h>
#include <cstdint>

// A coherent animated field shared by the region-specific matrix effects.
class LightboxNoiseField {
    const uint16_t scaleX_;
    const uint16_t scaleY_;
    const uint16_t speedDivider_;
    const uint16_t originX_ = random16();
    const uint16_t originY_ = random16();
    const uint16_t originZ_ = random16();
    uint16_t phase_ = originZ_;

public:
    LightboxNoiseField(uint16_t scaleX, uint16_t scaleY, uint16_t speedDivider)
        : scaleX_(scaleX ? scaleX : 1), scaleY_(scaleY ? scaleY : 1),
          speedDivider_(speedDivider ? speedDivider : 1) {
    }

    void latchTime(unsigned long timeElapsedInMillis);
    // Normalised noise; an optional X offset advects only callers that request it.
    uint8_t sample(uint16_t pixel, uint16_t physicalFrame,
                   uint16_t twiceCropOffset = 0, uint16_t xOffset = 0) const;
    CRGB colour(uint16_t pixel, uint16_t physicalFrame, const CRGBPalette16 &palette,
                uint16_t twiceCropOffset = 0) const;
};
