// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "GroundNoise2DEffect.h"

namespace {
const GroundNoise2DEffectFactory factoryInstance;
}
RenderableFactoryRef<CRGB> GroundNoise2DEffect::factory = &factoryInstance;

void GroundNoise2DEffect::beforeFrame(fract16 /* progress */, unsigned long timeElapsedInMillis) {
    field_.latchTime(timeElapsedInMillis);
}

void GroundNoise2DEffect::fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                                          fract16 /* progress */, unsigned long /* timeElapsedInMillis */) {
    if (size == 0 || size > matrixWidth_ || segmentIndex >= LIGHTBOX_GROUND_FRAMES.size()) return;
    const auto frame = LIGHTBOX_GROUND_FRAMES[segmentIndex].frameIndex;
    if (frame >= LIGHTBOX_FRAME_LED_COUNTS.size()) return;
    const uint16_t twiceCropOffset = matrixWidth_ - size;
    for (uint16_t pixel = 0; pixel < size; ++pixel) {
        pixels[pixel] = field_.colour(pixel, frame, context.palette.palette, twiceCropOffset);
    }
}
