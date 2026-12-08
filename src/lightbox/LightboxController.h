// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "LightboxLayer.h"
#include "LightboxComposition.h"
#include "LightboxStars.h"
#include "config/LightboxStarsConfig.h"
#include "config/LightboxStartupConfig.h"

// Two layers and a direct continuous Stars pass advance on one frame tick; main.cpp alone owns the physical strip.
class LightboxController {
    LightboxLayer ground_;
    LightboxLayer sky_;
    LightboxComposition composition_;
    std::vector<CRGB> output_;
    LightboxStarsState starsState_;
    const bool starsOnly_;
    const bool starsEnabled_;
    uint32_t startedAt_ = 0;
    uint32_t lastFrameAt_ = 0;
    bool started_ = false;
    bool startupFadeComplete_ = false;

public:
    explicit LightboxController(bool starsOnly = LIGHTBOX_STARS_ONLY,
                                bool starsEnabled = LIGHTBOX_STARS_ENABLED);
    bool update(uint32_t now);
    CRGB *leds() { return output_.data(); }
    uint16_t nbLeds() const { return output_.size(); }
    uint8_t brightness() const { return LIGHTBOX_OUTPUT_BRIGHTNESS; }
};
