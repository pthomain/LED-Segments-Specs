// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_PARAM_CONFIG_H
#define LIGHTBOX_PARAM_CONFIG_H

#include "LightboxLayoutConfig.h"
#include "effects/linear/swirl/SwirlEffect.h"

static std::map<uint8_t, uint16_t> lightboxParamSelector(
    RenderableType type,
    TypeInfo::ID renderableId,
    uint16_t layoutId,
    Mirror mirror
) {
    if (type == RenderableType::EFFECT &&
        (layoutId == LIGHTBOX_GROUND || layoutId == LIGHTBOX_SKY) &&
        SwirlEffect::factory->is(renderableId)) {
        // Gentle motion with a 12.8s palette-offset cycle.
        return {
            {SwirlEffect::PARAM_IS_REVERSIBLE, 0},
            {SwirlEffect::PARAM_SPEED_DIVIDER, 50}
        };
    }
    return {};
}

#endif // LIGHTBOX_PARAM_CONFIG_H
