// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxBrightnessOverlay.h"
#include "../LightboxSkyProfile.h"
#include <algorithm>

namespace {
const LightboxBrightnessOverlayFactory factoryInstance;
}
RenderableFactoryRef<CRGB> LightboxBrightnessOverlay::factory = &factoryInstance;

void LightboxBrightnessOverlay::fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                                                fract16 /* progress */, unsigned long /* timeElapsedInMillis */) {
    if (!pixels || size == 0) return;
    if (context.layoutId == LIGHTBOX_SKY) {
        const LightboxSkyProfile profile(segmentIndex);
        if (size > profile.size()) return;
        for (uint16_t pixel = 0; pixel < size; ++pixel) {
            const auto mask = profile.brightnessMask(pixel);
            pixels[pixel] = CRGB(mask, mask, mask);
        }
    } else if (context.layoutId == LIGHTBOX_GROUND) {
        const LightboxGroundProfile profile(segmentIndex);
        if (size > profile.size()) return;
        for (uint16_t pixel = 0; pixel < size; ++pixel) {
            const auto mask = profile.brightnessMask(pixel);
            pixels[pixel] = CRGB(mask, mask, mask);
        }
    }
}
