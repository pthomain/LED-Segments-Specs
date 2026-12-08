// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxSkyProfile.h"
#include "config/LightboxLayoutConfig.h"
#include "config/LightboxBrightnessConfig.h"

LightboxSkyProfile::LightboxSkyProfile(uint16_t segmentIndex) {
    if (segmentIndex >= LIGHTBOX_SKY_FRAMES.size() || LIGHTBOX_SKY_LENGTH == 0) return;
    const auto &sky = LIGHTBOX_SKY_FRAMES[segmentIndex];
    if (sky.frameIndex >= LIGHTBOX_FRAME_LED_COUNTS.size()) return;
    const auto frameSize = LIGHTBOX_FRAME_LED_COUNTS[sky.frameIndex];
    const uint32_t coreEnd = uint32_t(sky.startPixel) + LIGHTBOX_SKY_LENGTH;
    if (coreEnd > frameSize) return;

    uint16_t rowBegin = sky.startPixel;
    uint16_t rowEnd = coreEnd;
    for (const auto &ground : LIGHTBOX_GROUND_FRAMES) {
        if (ground.frameIndex != sky.frameIndex) continue;
        if (ground.mode == LightboxGroundMode::ENDS) {
            const uint32_t occupied = uint32_t(ground.startCount) + ground.endCount;
            if (occupied > frameSize) return;
            const uint16_t gapEnd = frameSize - ground.endCount;
            if (sky.startPixel < ground.startCount || coreEnd > gapEnd) return;
            rowBegin = ground.startCount;
            rowEnd = gapEnd;
        } else if (ground.mode != LightboxGroundMode::WHOLE && ground.mode != LightboxGroundMode::OFF) {
            return;
        }
        // WHOLE, OFF and missing Ground rows retain the original core window.
        break;
    }

    startPixel_ = rowBegin;
    size_ = rowEnd - rowBegin;
    coreBegin_ = sky.startPixel - rowBegin;
    coreEnd_ = coreEnd - rowBegin;
}

namespace {
uint8_t interpolateMask(uint8_t start, uint8_t end, uint32_t step, uint32_t length) {
    if (length == 0 || step >= length) return end;
    return (uint32_t(start) * (length - step) + uint32_t(end) * step + length / 2) / length;
}
}

uint8_t LightboxSkyProfile::brightnessMask(uint16_t pixel) const {
    if (!LIGHTBOX_SKY_ENABLED || pixel >= size_) return 0;
    const auto core = lightboxBrightnessMask(LIGHTBOX_SKY_BRIGHTNESS);
    if (pixel >= coreBegin_ && pixel < coreEnd_) return core;
    if (!LIGHTBOX_SKY_EXTENSIONS_VISIBLE) return 0;
    const auto edge = lightboxBrightnessMask(LIGHTBOX_SKY_EDGE_BRIGHTNESS);
    if (pixel < coreBegin_) {
        return interpolateMask(edge, core, pixel, coreBegin_);
    }
    // Measure the descending shoulder from the final full-brightness core LED.
    return interpolateMask(core, edge, uint32_t(pixel) - coreEnd_ + 1,
                           uint32_t(size_) - coreEnd_);
}
