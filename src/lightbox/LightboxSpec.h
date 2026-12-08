// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_SPEC_H
#define LIGHTBOX_SPEC_H

#include "config/LightboxEffectConfig.h"
#include "config/LightboxBrightnessConfig.h"
#include "config/LightboxLayoutConfig.h"
#include "config/LightboxOverlayConfig.h"
#include "config/LightboxParamConfig.h"
#include "config/LightboxTransitionConfig.h"
#include "engine/displayspec/DisplaySpec.h"

// Six frame loops, wired in series from the back of the box to the front.
// Each loop starts at bottom centre and follows clockwise strip order.
class LightboxSpec : public DisplaySpec {
public:
    static constexpr int LED_PIN = D7;
    static constexpr EOrder RGB_ORDER = GRB;

    const LightboxRegion region;

    explicit LightboxSpec(LightboxRegion region = LightboxRegion::GROUND): DisplaySpec(
        LayoutConfig(
            lightboxLayoutIds,
            lightboxLayoutNames,
            makeLightboxLayoutSelector(region),
            lightboxEffectSelector,
            lightboxOverlaySelector,
            lightboxTransitionSelector,
            lightboxParamSelector
        ),
        region == LightboxRegion::GROUND ? LIGHTBOX_GROUND_MAX_BRIGHTNESS : LIGHTBOX_SKY_BRIGHTNESS,
        20,   // Minimum scene duration in seconds.
        20,   // Maximum scene duration in seconds.
        3000, // Fade duration in milliseconds.
        0.0f  // Disable the separate Rainbow chance; Rainbow is in the shared pool.
    ), region(region) {
    }

    uint16_t layoutId() const {
        return lightboxLayoutForRegion(region);
    }

    const char *regionName() const {
        switch (region) {
            case LightboxRegion::SKY: return "Sky";
            case LightboxRegion::GROUND: default: return "Ground";
        }
    }

    const Palette &randomPalette() const override;
    RandomRenderable<CRGB> randomEffect(const Palette &palette) const;

    uint16_t nbLeds() const override;

    uint16_t nbSegments(uint16_t layoutId) const override;

    uint16_t segmentSize(uint16_t layoutId, uint16_t segmentIndex) const override;

    void mapLeds(
        uint16_t layoutId,
        uint16_t segmentIndex,
        uint16_t pixelIndex,
        fract16 progress,
        const std::function<void(uint16_t)> &onLedMapped
    ) const override;

    ~LightboxSpec() override = default;
};

#endif // LIGHTBOX_SPEC_H
