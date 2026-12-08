// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxComposition.h"

LightboxComposition::LightboxComposition(const LightboxSpec &geometry)
    : owners_(geometry.nbLeds(), Owner::OFF) {
    const auto claim = [&](uint16_t layout, Owner owner) {
        for (uint16_t segment = 0; segment < geometry.nbSegments(layout); ++segment) {
            for (uint16_t pixel = 0; pixel < geometry.segmentSize(layout, segment); ++pixel) {
                geometry.mapLeds(layout, segment, pixel, 0, [&](uint16_t led) {
                    if (led < owners_.size()) owners_[led] = owner;
                });
            }
        }
    };
    claim(LIGHTBOX_GROUND, Owner::GROUND);
    claim(LIGHTBOX_SKY, Owner::SKY);
}

void LightboxComposition::compose(const CRGB *ground, const CRGB *sky, CRGB *output) const {
    for (uint16_t led = 0; led < owners_.size(); ++led) {
        switch (owners_[led]) {
            case Owner::GROUND: output[led] = ground[led]; break;
            case Owner::SKY: output[led] = sky[led]; break;
            case Owner::OFF: output[led] = CRGB::Black; break;
        }
    }
}
