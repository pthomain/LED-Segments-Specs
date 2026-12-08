// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#pragma once

#include "LightboxSpec.h"
#include "engine/render/Renderer.h"
#include <cstdint>
#include <memory>
#include <vector>

// One scene timeline and renderer for a fixed region; the controller coordinates paired starts.
class LightboxLayer {
    std::shared_ptr<LightboxSpec> spec_;
    std::vector<CRGB> pixels_;
    Renderer renderer_;
    uint32_t lastSceneAt_ = 0;
    uint16_t sceneDurationInSeconds_ = 0;
    bool started_ = false;

public:
    explicit LightboxLayer(LightboxRegion region);
    LightboxLayer(const LightboxLayer &) = delete;
    LightboxLayer &operator=(const LightboxLayer &) = delete;

    bool sceneDue(uint32_t now) const;
    void changeScene(uint32_t now, const Palette &palette);
    void render(uint32_t now);
    const LightboxSpec &spec() const { return *spec_; }
    const CRGB *pixels() const { return pixels_.data(); }
};
