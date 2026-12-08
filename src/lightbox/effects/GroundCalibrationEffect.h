// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "../LightboxGroundProfile.h"
#include "engine/render/renderable/TypedRenderable.h"

class GroundCalibrationEffect : public Effect<GroundCalibrationEffect> {
public:
    explicit GroundCalibrationEffect(const RenderableContext &context): Effect(context) {}
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                          fract16 progress, unsigned long timeElapsedInMillis) override;
    static constexpr const char *name() { return "GroundCalibrationEffect"; }
    static RenderableFactoryRef<CRGB> factory;
};

class GroundCalibrationEffectFactory : public RenderableFactory<GroundCalibrationEffectFactory, GroundCalibrationEffect, CRGB> {
public:
    static Params declareParams() { return {}; }
};
