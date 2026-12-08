// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxNoiseField.h"
#include "engine/utils/Utils.h"

void LightboxNoiseField::latchTime(unsigned long timeElapsedInMillis) {
    phase_ = static_cast<uint16_t>(uint32_t(originZ_) + timeElapsedInMillis / speedDivider_);
}

uint8_t LightboxNoiseField::sample(uint16_t pixel, uint16_t physicalFrame,
                                  uint16_t twiceCropOffset, uint16_t xOffset) const {
    // Keep half-pixel crop offsets without floating point or changing pixel spacing.
    // Each product is widened before wrapping into the 16-bit noise coordinate.
    const auto column = static_cast<uint16_t>(uint32_t(pixel) * scaleX_);
    const auto crop = static_cast<uint16_t>(uint32_t(twiceCropOffset) * scaleX_ / 2);
    const auto x = static_cast<uint16_t>(uint32_t(originX_) + column + crop + xOffset);
    const auto y = static_cast<uint16_t>(uint32_t(originY_) + uint32_t(physicalFrame) * scaleY_);
    return LEDSegments::normaliseNoise(inoise8(x, y, phase_));
}

CRGB LightboxNoiseField::colour(uint16_t pixel, uint16_t physicalFrame,
                               const CRGBPalette16 &palette, uint16_t twiceCropOffset) const {
    return ColorFromPalette(palette, sample(pixel, physicalFrame, twiceCropOffset));
}
