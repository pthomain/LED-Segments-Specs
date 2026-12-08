// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_EFFECT_CONFIG_H
#define LIGHTBOX_EFFECT_CONFIG_H

#include "LightboxLayoutConfig.h"
#include "engine/palette/Palette.h"
#include <algorithm>
#include "effects/linear/swirl/SwirlEffect.h"
#include "effects/linear/gradient/GradientEffect.h"
#include "effects/linear/noise/NoiseEffect.h"
#include "../effects/DepthTideEffect.h"
#include "../effects/SkyNoise2DEffect.h"
#include "../effects/GroundNoise2DEffect.h"
#include "../effects/GroundCalibrationEffect.h"

// Ground weights total 100; normal Noise remains a commented option.
static RenderablesAndMirrors<CRGB> lightboxEffectSelector(uint16_t layoutId) {
    switch (layoutId) {
        case LIGHTBOX_GROUND:
            if (LIGHTBOX_GROUND_CALIBRATION) {
                return {just(GroundCalibrationEffect::factory), noMirrors<CRGB>};
            }
            return {
                {
                    {GroundNoise2DEffect::factory, 15},
                    {GradientEffect::factory, 15},
                    {DepthTideEffect::factory, 35},
                    {SwirlEffect::factory, 35},
                    // {NoiseEffect::factory, 1},
                },
                noMirrors<CRGB>
            };
        case LIGHTBOX_SKY:
            return {
                {{SkyNoise2DEffect::factory, 1}, {SwirlEffect::factory, 1}},
                noMirrors<CRGB>
            };
        default:
            return {{}, noMirrors<CRGB>};
    }
}


// Rainbow should vary within each frame, so exclude the uniform depth effect.
static RenderablesAndMirrors<CRGB> lightboxEffectSelectorForPalette(
    uint16_t layoutId, const Palette &palette
) {
    auto selected = lightboxEffectSelector(layoutId);
    if (palette.name == RAINBOW_PALETTE.name) {
        auto &effects = selected.first;
        effects.erase(std::remove_if(effects.begin(), effects.end(), [](const auto &entry) {
            return entry.first == DepthTideEffect::factory;
        }), effects.end());
    }
    return selected;
}

#endif // LIGHTBOX_EFFECT_CONFIG_H
