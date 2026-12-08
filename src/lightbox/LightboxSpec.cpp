// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#include "LightboxSpec.h"
#include "LightboxSkyProfile.h"
#include "config/LightboxPaletteConfig.h"
#include "engine/palette/StudioPalettes.h"
#include "effects/none/NoEffect.h"

const Palette &LightboxSpec::randomPalette() const {
    uint32_t totalWeight = 0;
    for (const auto &choice : LIGHTBOX_PALETTES) totalWeight += choice.weight;
    const uint32_t bucketSize = 65536u / totalWeight;
    const uint32_t limit = bucketSize * totalWeight;
    uint16_t selected;
    // Reject an incomplete final bucket to preserve the configured probabilities.
    do { selected = random16(); } while (selected >= limit);
    // Use equal contiguous buckets rather than the PRNG's short-period low bits.
    uint32_t bucket = selected / bucketSize;
    for (const auto &choice : LIGHTBOX_PALETTES) {
        if (bucket < choice.weight) return *choice.palette;
        bucket -= choice.weight;
    }
    return *LIGHTBOX_PALETTES.back().palette;
}


RandomRenderable<CRGB> LightboxSpec::randomEffect(const Palette &palette) const {
    if (palette.name != RAINBOW_PALETTE.name) return config.randomEffect();

    // Keep Rainbow in its region layout and renormalise the remaining weights.
    const uint16_t layout = layoutId();
    const auto selected = lightboxEffectSelectorForPalette(layout, palette);
    const auto &effects = selected.first;
    if (effects.empty()) return {layout, NoEffect::factory, Mirror::NONE};
    const auto effect = pickRandomWeightedItem(effects, NoEffect::factory);
    const auto mirror = pickRandomWeightedItem(selected.second(effect), Mirror::NONE);
    return {layout, effect, mirror};
}

uint16_t LightboxSpec::nbLeds() const {
    uint16_t total = 0;
    for (const auto count: LIGHTBOX_FRAME_LED_COUNTS) {
        total += count;
    }
    return total;
}

uint16_t LightboxSpec::nbSegments(uint16_t layoutId) const {
    switch (layoutId) {
        case LIGHTBOX_LEDS_IN_FRAME: return LIGHTBOX_FRAME_LED_COUNTS.size();
        case LIGHTBOX_GROUND: return LIGHTBOX_GROUND_FRAMES.size();
        case LIGHTBOX_SKY: return LIGHTBOX_SKY_FRAMES.size();
        case LIGHTBOX_FRAMES_IN_BOX: return 1;
        default: return 0;
    }
}

uint16_t LightboxSpec::segmentSize(uint16_t layoutId, uint16_t segmentIndex) const {
    switch (layoutId) {
        case LIGHTBOX_LEDS_IN_FRAME:
            return segmentIndex < LIGHTBOX_FRAME_LED_COUNTS.size()
                ? LIGHTBOX_FRAME_LED_COUNTS[segmentIndex] : 0;
        case LIGHTBOX_FRAMES_IN_BOX:
            return segmentIndex == 0 ? LIGHTBOX_FRAME_LED_COUNTS.size() : 0;
        case LIGHTBOX_SKY:
            return LightboxSkyProfile(segmentIndex).size();
        case LIGHTBOX_GROUND: {
            if (segmentIndex >= LIGHTBOX_GROUND_FRAMES.size()) return 0;
            const auto &ground = LIGHTBOX_GROUND_FRAMES[segmentIndex];
            if (ground.frameIndex >= LIGHTBOX_FRAME_LED_COUNTS.size()) return 0;
            switch (ground.mode) {
                case LightboxGroundMode::WHOLE:
                    return LIGHTBOX_FRAME_LED_COUNTS[ground.frameIndex];
                case LightboxGroundMode::ENDS: {
                    const uint32_t count = uint32_t(ground.startCount) + ground.endCount;
                    // Reject overlapping groups if the measured counts change.
                    return count <= LIGHTBOX_FRAME_LED_COUNTS[ground.frameIndex] ? count : 0;
                }
                case LightboxGroundMode::OFF:
                default:
                    return 0;
            }
        }
        default: return 0;
    }
}

void LightboxSpec::mapLeds(
    uint16_t layoutId,
    uint16_t segmentIndex,
    uint16_t pixelIndex,
    fract16 /* progress */,
    const std::function<void(uint16_t)> &onLedMapped
) const {
    if (pixelIndex >= segmentSize(layoutId, segmentIndex)) {
        return;
    }

    uint16_t frameIndex = segmentIndex;
    if (layoutId == LIGHTBOX_FRAMES_IN_BOX) frameIndex = pixelIndex;
    else if (layoutId == LIGHTBOX_GROUND) frameIndex = LIGHTBOX_GROUND_FRAMES[segmentIndex].frameIndex;
    else if (layoutId == LIGHTBOX_SKY) frameIndex = LIGHTBOX_SKY_FRAMES[segmentIndex].frameIndex;

    uint16_t frameStart = 0;
    for (uint16_t frame = 0; frame < frameIndex; ++frame) {
        frameStart += LIGHTBOX_FRAME_LED_COUNTS[frame];
    }

    if (layoutId == LIGHTBOX_FRAMES_IN_BOX) {
        // One virtual pixel colours the entire physical frame at that depth.
        for (uint16_t led = 0; led < LIGHTBOX_FRAME_LED_COUNTS[frameIndex]; ++led) {
            onLedMapped(frameStart + led);
        }
    } else if (layoutId == LIGHTBOX_SKY) {
        // The core window and its extensions form one contiguous upper arc.
        onLedMapped(frameStart + LightboxSkyProfile(segmentIndex).startPixel() + pixelIndex);
    } else if (layoutId == LIGHTBOX_GROUND) {
        const auto &ground = LIGHTBOX_GROUND_FRAMES[segmentIndex];
        uint16_t framePixel = pixelIndex;
        if (ground.mode == LightboxGroundMode::ENDS && pixelIndex >= ground.startCount) {
            // Skip the upper part of the frame without reversing either group.
            framePixel = LIGHTBOX_FRAME_LED_COUNTS[frameIndex] - ground.endCount
                         + (pixelIndex - ground.startCount);
        }
        onLedMapped(frameStart + framePixel);
    } else {
        // Individual LEDs advance clockwise from bottom centre.
        onLedMapped(frameStart + pixelIndex);
    }
}
