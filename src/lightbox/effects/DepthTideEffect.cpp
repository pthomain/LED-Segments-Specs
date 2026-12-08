// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "DepthTideEffect.h"
#include "../LightboxSkyProfile.h"
#include <algorithm>

namespace {
constexpr uint16_t INVALID_FRAME = UINT16_MAX;
const DepthTideEffectFactory factoryInstance;

uint16_t configuredSize(uint16_t layout, uint16_t segment, uint16_t &frame) {
    frame = INVALID_FRAME;
    if (layout == LIGHTBOX_GROUND) {
        if (segment >= LIGHTBOX_GROUND_FRAMES.size()) return 0;
        const auto &ground = LIGHTBOX_GROUND_FRAMES[segment];
        if (ground.frameIndex >= LIGHTBOX_FRAME_LED_COUNTS.size()) return 0;
        const auto count = LIGHTBOX_FRAME_LED_COUNTS[ground.frameIndex];
        uint32_t size = 0;
        if (ground.mode == LightboxGroundMode::WHOLE) size = count;
        else if (ground.mode == LightboxGroundMode::ENDS) size = uint32_t(ground.startCount) + ground.endCount;
        if (size == 0 || size > count) return 0;
        frame = ground.frameIndex;
        return static_cast<uint16_t>(size);
    }
    if (layout == LIGHTBOX_SKY) {
        if (segment >= LIGHTBOX_SKY_FRAMES.size()) return 0;
        const LightboxSkyProfile profile(segment);
        if (profile.size() == 0) return 0;
        frame = LIGHTBOX_SKY_FRAMES[segment].frameIndex;
        return profile.size();
    }
    return 0;
}
} // namespace

RenderableFactoryRef<CRGB> DepthTideEffect::factory = &factoryInstance;

DepthTideEffect::DepthTideEffect(const RenderableContext &context) : Effect(context) {
    uint16_t first = INVALID_FRAME, last = 0;
    // A common physical span keeps Ground and Sky aligned when their rows differ.
    for (const auto layout : {LIGHTBOX_GROUND, LIGHTBOX_SKY}) {
        const auto count = layout == LIGHTBOX_GROUND ? LIGHTBOX_GROUND_FRAMES.size() : LIGHTBOX_SKY_FRAMES.size();
        for (size_t segment = 0; segment < count; ++segment) {
            uint16_t frame;
            if (configuredSize(layout, static_cast<uint16_t>(segment), frame) == 0) continue;
            first = std::min(first, frame);
            last = std::max(last, frame);
        }
    }
    if (first != INVALID_FRAME) {
        firstFrame_ = first;
        depthSpan_ = last - first + 1;
    }
}

void DepthTideEffect::fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segmentIndex,
                                      fract16 progress, unsigned long /* timeElapsedInMillis */) {
    if (!pixels || size == 0 || depthSpan_ == 0 || segmentIndex >= context.nbSegments) return;
    uint16_t frame;
    const auto expectedSize = configuredSize(context.layoutId, segmentIndex, frame);
    if (expectedSize == 0 || size > expectedSize || frame < firstFrame_
        || uint32_t(frame - firstFrame_) >= depthSpan_) return;

    // Both scene endpoints map to phase0, so a new scene closes the colour loop.
    const auto phase = static_cast<uint8_t>(uint32_t(progress) * 256u / 65535u);
    const auto depthOffset = uint32_t(frame - firstFrame_) * 256u / depthSpan_;
    const auto paletteIndex = static_cast<uint8_t>(128u + phase + 256u - depthOffset);
    const auto colour = ColorFromPalette(context.palette.palette, paletteIndex, 255, LINEARBLEND);
    std::fill_n(pixels, size, colour);
}
