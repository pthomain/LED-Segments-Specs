// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxStars.h"
#include "engine/palette/StudioPalettes.h"
#include "config/LightboxBrightnessConfig.h"
#include "config/LightboxStarsConfig.h"
#include <algorithm>

const CRGBPalette16 &lightboxStarsNoisePalette() {
    return LEDSegments::STUDIO_FROSTED_NIGHT_PALETTE.palette;
}

const char *lightboxStarsNoisePaletteName() {
    return LEDSegments::STUDIO_FROSTED_NIGHT_PALETTE.name.c_str();
}

uint8_t lightboxStarsBrightness(uint32_t elapsed) {
    constexpr uint16_t period = LIGHTBOX_STARS_BRIGHTNESS_PERIOD_MILLIS;
    static_assert(period > 0);
    constexpr uint8_t peak = LIGHTBOX_STARS_BRIGHTNESS;
    constexpr uint8_t low = peak > LIGHTBOX_STARS_BRIGHTNESS_SWING
        ? peak - LIGHTBOX_STARS_BRIGHTNESS_SWING : 0;
    const uint16_t phase = uint16_t(16384u + (elapsed % period) * 65536u / period);
    const uint32_t wave = int32_t(sin16(phase)) + 32768;
    return low + (wave * (peak - low) + 32767u) / 65535u;
}

void renderLightboxStars(LightboxStarsState &state, uint32_t elapsed,
                        CRGB *output, uint16_t outputSize, uint16_t starCount, bool sparkleEnabled) {
    constexpr uint32_t period = uint32_t(LIGHTBOX_STARS_GAP_MILLIS) + LIGHTBOX_STARS_OFF_MILLIS;
    static_assert(LIGHTBOX_STARS_GAP_MILLIS > 0 && LIGHTBOX_STARS_OFF_MILLIS > 0 && period <= UINT16_MAX);
    static_assert(LIGHTBOX_STARS_DARK_CLUSTERS > 0);
    static_assert(LIGHTBOX_STARS_CLUSTER_MIN_LEDS >= 2 &&
                  LIGHTBOX_STARS_CLUSTER_MAX_LEDS >= LIGHTBOX_STARS_CLUSTER_MIN_LEDS);
    const uint32_t delta = elapsed - state.lastElapsed_;
    state.lastElapsed_ = elapsed;
    // Reduce a long gap before addition, preserving timing through uint32_t wrap.
    const uint32_t advanced = uint32_t(state.phase_) + delta % period;
    const bool newCycle = delta >= period || advanced >= period;
    state.phase_ = advanced % period;
    const bool gapPhase = state.phase_ < LIGHTBOX_STARS_GAP_MILLIS;
    const uint16_t count = std::min(outputSize, starCount);
    if (newCycle || gapPhase || count != state.selectedCount_) state.clustersChosen_ = false;
    if (!output || count == 0) return;
    const auto level = lightboxBrightnessMask(lightboxStarsBrightness(elapsed));
    state.noise_.latchTime(elapsed);
    const auto drift = static_cast<uint16_t>(elapsed / LIGHTBOX_STARS_NOISE_DRIFT_DIVIDER);
    const auto &palette = lightboxStarsNoisePalette();
    for (uint16_t pixel = 0; pixel < count; ++pixel) {
        const auto noise = state.noise_.sample(pixel, 0, 0, drift);
        const auto colour = ColorFromPalette(palette, noise, 255, LINEARBLEND_NOWRAP);
        output[pixel] = CRGB(uint16_t(colour.r) * level / 255,
                             uint16_t(colour.g) * level / 255,
                             uint16_t(colour.b) * level / 255);
    }
    // Apply the sparkle mask last; returning pixels reveal the current cloud field.
    if (!sparkleEnabled || gapPhase || count < LIGHTBOX_STARS_CLUSTER_MIN_LEDS) return;

    if (!state.clustersChosen_) {
        // Refresh only the mask sequence from its own field, far from the palette
        // coordinates. Keep the chosen clusters fixed for the full blackout window.
        state.sparkleNoise_.latchTime(elapsed);
        const uint16_t maskNoise =
            (uint16_t(state.sparkleNoise_.sample(0, 0, 0, state.sparkleNoiseOffset_)) << 8) |
            state.sparkleNoise_.sample(2, 0, 0, state.sparkleNoiseOffset_);
        state.randomState_ ^= maskNoise;
        const auto randomBelow = [&](uint16_t limit) -> uint16_t {
            // A private full-period generator keeps Ground/Sky randomness independent.
            state.randomState_ = uint16_t(uint32_t(state.randomState_) * 2053u + 13849u);
            return (uint32_t(state.randomState_) * limit) >> 16;
        };
        constexpr uint16_t minSize = LIGHTBOX_STARS_CLUSTER_MIN_LEDS;
        constexpr uint16_t maxSize = LIGHTBOX_STARS_CLUSTER_MAX_LEDS;
        // Each sector reserves a lit pixel after its cluster, preventing adjacent
        // clusters from merging. Tiny outputs can still hold one bounded cluster.
        const uint16_t capacity = std::max<uint16_t>(1, count / (minSize + 1u));
        state.darkClusterCount_ = std::min<uint16_t>(LIGHTBOX_STARS_DARK_CLUSTERS, capacity);
        const uint16_t rotation = randomBelow(count);
        const uint16_t gap = state.darkClusterCount_ > 1 ? 1 : 0;
        for (uint8_t cluster = 0; cluster < state.darkClusterCount_; ++cluster) {
            const uint16_t sectorStart = uint32_t(cluster) * count / state.darkClusterCount_;
            const uint16_t sectorEnd = uint32_t(cluster + 1u) * count / state.darkClusterCount_;
            const uint16_t sectorSize = sectorEnd - sectorStart;
            const uint16_t largest = std::min<uint16_t>(maxSize, sectorSize - gap);
            const uint16_t length = minSize + randomBelow(largest - minSize + 1u);
            const uint16_t offset = randomBelow(sectorSize - gap - length + 1u);
            state.darkStarts_[cluster] = (uint32_t(rotation) + sectorStart + offset) % count;
            state.darkLengths_[cluster] = length;
        }
        state.selectedCount_ = count;
        state.clustersChosen_ = true;
    }
    for (uint8_t cluster = 0; cluster < state.darkClusterCount_; ++cluster) {
        for (uint8_t pixel = 0; pixel < state.darkLengths_[cluster]; ++pixel) {
            output[(uint32_t(state.darkStarts_[cluster]) + pixel) % count] = CRGB::Black;
        }
    }
}
