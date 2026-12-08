// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "LightboxLayoutConfig.h"

inline constexpr bool LIGHTBOX_GROUND_CALIBRATION = false;

struct LightboxGroundCornerConfig {
    uint16_t frameIndex; // Zero-based physical frame.
    uint16_t leftDistance;
    uint16_t rightDistance;
};

// LED distance from bottom centre outwards on each arm; the corner itself is red.
// Left is the strip-start arm; right is the strip-end arm in clockwise order.
// Visual calibration corrections applied; frame 1 now belongs to Stars.
inline constexpr std::array LIGHTBOX_GROUND_CORNERS = {
    // LightboxGroundCornerConfig{0, 6, 6}, // Frame 1 belongs to Stars.
    // LightboxGroundCornerConfig{1, 0, 0}, // Frame 2 disabled.
    LightboxGroundCornerConfig{2, 4, 1},
    LightboxGroundCornerConfig{3, 4, 2},
    LightboxGroundCornerConfig{4, 4, 2},
    LightboxGroundCornerConfig{5, 4, 3}
};
