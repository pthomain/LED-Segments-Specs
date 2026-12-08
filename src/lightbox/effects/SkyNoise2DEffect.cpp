// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "SkyNoise2DEffect.h"

namespace {
const SkyNoise2DEffectFactory factoryInstance;
}
RenderableFactoryRef<CRGB> SkyNoise2DEffect::factory = &factoryInstance;

void SkyNoise2DEffect::beforeFrame(fract16 /* progress */, unsigned long timeElapsedInMillis) {
    // All rows sample the same instant, even if rendering spans a clock tick.
    field_.latchTime(timeElapsedInMillis);
}

void SkyNoise2DEffect::fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                                       fract16 /* progress */, unsigned long /* timeElapsedInMillis */) {
    if (size == 0 || segmentIndex >= LIGHTBOX_SKY_FRAMES.size()) return;
    const auto frame = LIGHTBOX_SKY_FRAMES[segmentIndex].frameIndex;
    if (frame >= LIGHTBOX_FRAME_LED_COUNTS.size()) return;
    // Keep physical depth spacing when a frame is commented out of the layout.
    for (uint16_t pixel = 0; pixel < size; ++pixel) {
        pixels[pixel] = field_.colour(pixel, frame, context.palette.palette);
    }
}
