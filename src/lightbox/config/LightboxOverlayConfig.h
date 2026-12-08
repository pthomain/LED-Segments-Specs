// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_OVERLAY_CONFIG_H
#define LIGHTBOX_OVERLAY_CONFIG_H

#include "LightboxLayoutConfig.h"
#include "../overlays/LightboxBrightnessOverlay.h"

static RenderablesAndMirrors<CRGB> lightboxOverlaySelector(uint16_t layoutId) {
    if (layoutId == LIGHTBOX_GROUND || layoutId == LIGHTBOX_SKY) {
        return {just(LightboxBrightnessOverlay::factory), noMirrors<CRGB>};
    }
    return {{}, noMirrors<CRGB>};
}

#endif // LIGHTBOX_OVERLAY_CONFIG_H
