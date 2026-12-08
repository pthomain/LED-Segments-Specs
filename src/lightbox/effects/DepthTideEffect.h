// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "../config/LightboxLayoutConfig.h"
#include "engine/render/renderable/TypedRenderable.h"

// A broad colour wave travels through physical frame depth, not around the strip.
class DepthTideEffect : public Effect<DepthTideEffect> {
    uint16_t firstFrame_ = 0;
    uint16_t depthSpan_ = 0;

public:
    explicit DepthTideEffect(const RenderableContext &context);
    // Retain the outgoing wave through a fade, including when a frame was delayed.
    bool synchronizeProgressDuringTransition() const override { return false; }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                          fract16 progress, unsigned long timeElapsedInMillis) override;
    static constexpr const char *name() { return "DepthTideEffect"; }
    static RenderableFactoryRef<CRGB> factory;
};

class DepthTideEffectFactory : public RenderableFactory<DepthTideEffectFactory, DepthTideEffect, CRGB> {
public:
    static Params declareParams() { return {}; }
};
