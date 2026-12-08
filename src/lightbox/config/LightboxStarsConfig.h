// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include <cstdint>

// Retain the Stars tuning for later; the active display runs Ground and Sky only.
inline constexpr bool LIGHTBOX_STARS_ONLY = false;
inline constexpr bool LIGHTBOX_STARS_ENABLED = false;
inline constexpr bool LIGHTBOX_STARS_SPARKLE_ENABLED = true;
inline constexpr uint16_t LIGHTBOX_STARS_GAP_MILLIS = 200;
inline constexpr uint16_t LIGHTBOX_STARS_OFF_MILLIS = 200;
inline constexpr uint8_t LIGHTBOX_STARS_DARK_CLUSTERS = 3;
inline constexpr uint8_t LIGHTBOX_STARS_CLUSTER_MIN_LEDS = 2;
inline constexpr uint8_t LIGHTBOX_STARS_CLUSTER_MAX_LEDS = 4;

// Gently breathe below the configured Stars brightness ceiling.
inline constexpr uint8_t LIGHTBOX_STARS_BRIGHTNESS_SWING = 10;
inline constexpr uint16_t LIGHTBOX_STARS_BRIGHTNESS_PERIOD_MILLIS = 4000;

// The palette field and sparkle selector have independent origins and sampling coordinates.
inline constexpr uint16_t LIGHTBOX_STARS_NOISE_SCALE = 64;
inline constexpr uint16_t LIGHTBOX_STARS_NOISE_SPEED_DIVIDER = 40;
inline constexpr uint16_t LIGHTBOX_STARS_NOISE_DRIFT_DIVIDER = 4;

// Select blackout positions from a separate part of a separately seeded field.
inline constexpr uint16_t LIGHTBOX_STARS_SPARKLE_NOISE_SCALE = 256;
inline constexpr uint16_t LIGHTBOX_STARS_SPARKLE_NOISE_SPEED_DIVIDER = 40;
inline constexpr uint16_t LIGHTBOX_STARS_SPARKLE_NOISE_OFFSET = 0x8000;
