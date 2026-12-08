// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include <cstdint>

// Extend a Sky core through the unused gap between the physical Ground arms.
class LightboxSkyProfile {
    uint16_t startPixel_ = 0;
    uint16_t size_ = 0;
    uint16_t coreBegin_ = 0;
    uint16_t coreEnd_ = 0;

public:
    explicit LightboxSkyProfile(uint16_t segmentIndex);
    uint16_t startPixel() const { return startPixel_; }
    uint16_t size() const { return size_; }
    uint8_t brightnessMask(uint16_t pixel) const;
};
