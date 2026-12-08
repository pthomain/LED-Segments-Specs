// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "GroundCalibrationEffect.h"

namespace {
const GroundCalibrationEffectFactory factoryInstance;
}
RenderableFactoryRef<CRGB> GroundCalibrationEffect::factory = &factoryInstance;

void GroundCalibrationEffect::fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                                              fract16 /* progress */, unsigned long /* timeElapsedInMillis */) {
    const LightboxGroundProfile profile(segmentIndex);
    if (size == 0 || size > profile.size()) return;
    for (uint16_t pixel = 0; pixel < size; ++pixel) {
        const auto position = profile.position(pixel);
        pixels[pixel] = position.onArm && position.distance <= position.cornerDistance ? CRGB::Red : CRGB::Blue;
    }
}
