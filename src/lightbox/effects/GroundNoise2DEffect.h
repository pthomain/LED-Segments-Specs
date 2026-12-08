// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "../config/LightboxLayoutConfig.h"
#include "LightboxNoiseField.h"
#include "engine/render/renderable/TypedRenderable.h"

// Short rows crop the centre of one matrix whose width is the longest Ground row.
class GroundNoise2DEffect : public Effect<GroundNoise2DEffect> {
    const uint16_t matrixWidth_;
    LightboxNoiseField field_;

public:
    static constexpr uint8_t PARAM_SCALE_X = 0;
    static constexpr uint8_t PARAM_SCALE_Y = 1;
    static constexpr uint8_t PARAM_SPEED_DIVIDER = 2;

    explicit GroundNoise2DEffect(const RenderableContext &context)
        : Effect(context), matrixWidth_(context.maxSegmentSize),
          field_(param(PARAM_SCALE_X), param(PARAM_SCALE_Y), param(PARAM_SPEED_DIVIDER)) {
    }

    void beforeFrame(fract16 progress, unsigned long timeElapsedInMillis) override;
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                          fract16 progress, unsigned long timeElapsedInMillis) override;

    static constexpr const char *name() { return "GroundNoise2DEffect"; }
    static RenderableFactoryRef<CRGB> factory;
};

class GroundNoise2DEffectFactory : public RenderableFactory<GroundNoise2DEffectFactory, GroundNoise2DEffect, CRGB> {
public:
    static Params declareParams() {
        return {
            {GroundNoise2DEffect::PARAM_SCALE_X, 64},
            {GroundNoise2DEffect::PARAM_SCALE_Y, 64},
            {GroundNoise2DEffect::PARAM_SPEED_DIVIDER, 40}
        };
    }
};
