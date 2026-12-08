// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "../LightboxGroundProfile.h"
#include "../config/LightboxBrightnessConfig.h"
#include "engine/render/renderable/TypedRenderable.h"

// Ground's spatial compensation and Sky's constant level share one output ceiling.
class LightboxBrightnessOverlay : public Overlay<LightboxBrightnessOverlay> {
public:
    explicit LightboxBrightnessOverlay(const RenderableContext &context): Overlay(context) {}
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                          fract16 progress, unsigned long timeElapsedInMillis) override;
    WeightedOperations operations() { return just(RenderableOperation::OVERLAY_MULTIPLY); }
    static constexpr const char *name() { return "LightboxBrightnessOverlay"; }
    static RenderableFactoryRef<CRGB> factory;
};

class LightboxBrightnessOverlayFactory : public RenderableFactory<LightboxBrightnessOverlayFactory, LightboxBrightnessOverlay, CRGB> {
public:
    static Params declareParams() { return {}; }
};
