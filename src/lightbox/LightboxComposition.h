// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "LightboxSpec.h"
#include <vector>

// Geometry determines Ground/Sky ownership; the direct Stars pass runs afterwards.
class LightboxComposition {
    enum class Owner : uint8_t { OFF, GROUND, SKY };
    std::vector<Owner> owners_;

public:
    explicit LightboxComposition(const LightboxSpec &geometry);
    uint16_t nbLeds() const { return owners_.size(); }
    void compose(const CRGB *ground, const CRGB *sky, CRGB *output) const;
};
