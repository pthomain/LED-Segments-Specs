// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include <FastLED.h>
#include <cstdint>
#include <array>
#include "config/LightboxStarsConfig.h"
#include "effects/LightboxNoiseField.h"

// Independent palette/mask noise, timing and a private sparkle sequence; no pixel buffer.
class LightboxStarsState {
    uint16_t randomState_ = random16();
    LightboxNoiseField noise_{LIGHTBOX_STARS_NOISE_SCALE, 1, LIGHTBOX_STARS_NOISE_SPEED_DIVIDER};
    LightboxNoiseField sparkleNoise_{LIGHTBOX_STARS_SPARKLE_NOISE_SCALE, 1,
                                     LIGHTBOX_STARS_SPARKLE_NOISE_SPEED_DIVIDER};
    const uint16_t sparkleNoiseOffset_;
    uint32_t lastElapsed_ = 0;
    uint16_t phase_ = 0;
    std::array<uint16_t, LIGHTBOX_STARS_DARK_CLUSTERS> darkStarts_{};
    std::array<uint8_t, LIGHTBOX_STARS_DARK_CLUSTERS> darkLengths_{};
    uint16_t selectedCount_ = 0;
    uint8_t darkClusterCount_ = 0;
    bool clustersChosen_ = false;

public:
    explicit LightboxStarsState(uint16_t sparkleNoiseOffset = LIGHTBOX_STARS_SPARKLE_NOISE_OFFSET)
        : sparkleNoiseOffset_(sparkleNoiseOffset) {}

private:
    friend void renderLightboxStars(LightboxStarsState &, uint32_t, CRGB *, uint16_t, uint16_t, bool);
};

uint8_t lightboxStarsBrightness(uint32_t elapsed);
const CRGBPalette16 &lightboxStarsNoisePalette();
const char *lightboxStarsNoisePaletteName();
void renderLightboxStars(LightboxStarsState &state, uint32_t elapsed,
                        CRGB *output, uint16_t outputSize, uint16_t starCount,
                        bool sparkleEnabled = LIGHTBOX_STARS_SPARKLE_ENABLED);
