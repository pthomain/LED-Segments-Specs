// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "config/LightboxGroundCalibrationConfig.h"

struct LightboxGroundPosition {
    bool valid = false;
    bool onArm = false;
    uint16_t distance = 0;
    uint16_t cornerDistance = 0;
    uint16_t edgeDistance = 0;
};

// Physical bottom-centre/corner/side positions, independent of logical row order.
class LightboxGroundProfile {
    uint16_t size_ = 0;
    uint16_t leftCount_ = 0;
    uint16_t rightStart_ = 0;
    uint16_t rightCount_ = 0;
    uint16_t leftCorner_ = 0;
    uint16_t rightCorner_ = 0;
    uint8_t centreBrightness_ = 0;

public:
    explicit LightboxGroundProfile(uint16_t segmentIndex);
    uint16_t size() const { return size_; }
    LightboxGroundPosition position(uint16_t pixel) const;
    uint8_t brightnessMask(uint16_t pixel) const;
};
