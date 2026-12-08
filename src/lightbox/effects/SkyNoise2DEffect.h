// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "../config/LightboxLayoutConfig.h"
#include "LightboxNoiseField.h"
#include "engine/render/renderable/TypedRenderable.h"

// A moving noise field sampled across pixels (X) and physical frame depth (Y).
class SkyNoise2DEffect : public Effect<SkyNoise2DEffect> {
    LightboxNoiseField field_;

public:
    static constexpr uint8_t PARAM_SCALE_X = 0;
    static constexpr uint8_t PARAM_SCALE_Y = 1;
    static constexpr uint8_t PARAM_SPEED_DIVIDER = 2;

    explicit SkyNoise2DEffect(const RenderableContext &context)
        : Effect(context),
          field_(param(PARAM_SCALE_X), param(PARAM_SCALE_Y), param(PARAM_SPEED_DIVIDER)) {
    }

    void beforeFrame(fract16 progress, unsigned long timeElapsedInMillis) override;
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                          fract16 progress, unsigned long timeElapsedInMillis) override;

    static constexpr const char *name() { return "SkyNoise2DEffect"; }
    static RenderableFactoryRef<CRGB> factory;
};

class SkyNoise2DEffectFactory : public RenderableFactory<SkyNoise2DEffectFactory, SkyNoise2DEffect, CRGB> {
public:
    static Params declareParams() {
        return {
            {SkyNoise2DEffect::PARAM_SCALE_X, 64},
            {SkyNoise2DEffect::PARAM_SCALE_Y, 64},
            {SkyNoise2DEffect::PARAM_SPEED_DIVIDER, 40}
        };
    }
};
