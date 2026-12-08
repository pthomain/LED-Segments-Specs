// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#ifndef LIGHTBOX_TRANSITION_CONFIG_H
#define LIGHTBOX_TRANSITION_CONFIG_H

#include "LightboxLayoutConfig.h"
#include "transitions/fade/FadeTransition.h"

static RenderablesAndMirrors<uint8_t> lightboxTransitionSelector(uint16_t layoutId) {
    return {just(FadeTransition::factory), noMirrors<uint8_t>};
}

#endif // LIGHTBOX_TRANSITION_CONFIG_H
