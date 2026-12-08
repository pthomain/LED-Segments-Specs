// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "engine/palette/Palette.h"
#include "engine/palette/StudioPalettes.h"
#include <array>
#include <cstdint>

struct LightboxPaletteChoice {
    const LEDSegments::Palette *palette;
    uint16_t weight;
};

// The controller chooses once from this pool for each paired Ground/Sky scene.
// Total weight 200: Rainbow gets 15%; the other 10 palettes get 8.5% each.
// Keep TU-local storage because the library Rainbow palette is TU-local too.
static const std::array<LightboxPaletteChoice, 11> LIGHTBOX_PALETTES{{
    {&LEDSegments::STUDIO_FIR_AND_BRASS_VIBRANT_PALETTE, 17},
    {&LEDSegments::STUDIO_WINTER_DUSK_VIBRANT_PALETTE, 17},
    {&LEDSegments::STUDIO_JUNIPER_MIST_VIBRANT_PALETTE, 17},
    {&LEDSegments::STUDIO_HOLLY_AND_GOLD_PALETTE, 17},
    {&LEDSegments::STUDIO_VELVET_RIBBON_PALETTE, 17},
    {&LEDSegments::STUDIO_LANTERN_PINE_PALETTE, 17},
    {&LEDSegments::STUDIO_MIDNIGHT_BELLS_PALETTE, 17},
    {&LEDSegments::STUDIO_WINTER_BERRIES_PALETTE, 17},
    {&LEDSegments::STUDIO_CHRISTMAS_EVE_PALETTE, 17},
    {&LEDSegments::STUDIO_MULLED_WINE_PALETTE, 17},
    {&LEDSegments::RAINBOW_PALETTE, 30},
}};
