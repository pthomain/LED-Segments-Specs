// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxLayer.h"

LightboxLayer::LightboxLayer(LightboxRegion region)
    : spec_(std::make_shared<LightboxSpec>(region)),
      pixels_(spec_->nbLeds(), CRGB::Black),
      renderer_(spec_, pixels_.data()) {
}

void LightboxLayer::changeScene(uint32_t now, const Palette &palette) {
    const auto &config = spec_->config;
    const auto [effectLayout, effectFactory, effectMirror] = spec_->randomEffect(palette);
    const auto [transitionLayout, transitionFactory, transitionMirror] = config.randomTransition();
    const auto [overlayLayout, overlayFactory, overlayMirror] = config.randomOverlay();

    sceneDurationInSeconds_ = spec_->minEffectDurationsInSecs == spec_->maxEffectDurationsInSecs
        ? spec_->minEffectDurationsInSecs
        : random16(spec_->minEffectDurationsInSecs, spec_->maxEffectDurationsInSecs);
    const uint16_t sceneFrames = sceneDurationInSeconds_ * spec_->fps;
    const uint16_t fadeFrames = spec_->transitionDurationInMillis > 0
        ? uint32_t(spec_->fps) * uint16_t(spec_->transitionDurationInMillis) / 1000 : 0;
    PolarCoordsMapper mapper = [spec = spec_](uint16_t pixel) { return spec->toPolarCoords(pixel); };

    const auto makeContext = [&](RenderableType type, uint16_t layout, auto factory,
                                 Mirror mirror, uint16_t frames, const Palette &colours) {
        auto parameters = config.params(type, factory->id, layout, mirror);
        if (parameters.empty()) parameters = factory->params();
        uint16_t maxSize = 0;
        for (uint16_t segment = 0; segment < spec_->nbSegments(layout); ++segment) {
            const auto size = spec_->segmentSize(layout, segment);
            if (size > maxSize) maxSize = size;
        }
        return RenderableContext(maxSize, spec_->nbSegments(layout), frames,
                                 layout, colours, mirror, parameters, mapper);
    };
    const auto effectContext = makeContext(RenderableType::EFFECT, effectLayout, effectFactory,
                                          effectMirror, sceneFrames, palette);
    const auto overlayContext = makeContext(RenderableType::OVERLAY, overlayLayout, overlayFactory,
                                           overlayMirror, sceneFrames, NO_PALETTE);
    const auto transitionContext = makeContext(RenderableType::TRANSITION, transitionLayout, transitionFactory,
                                              transitionMirror, fadeFrames, NO_PALETTE);
    renderer_.changeEffect(effectFactory->create(effectContext), overlayFactory->create(overlayContext),
                           transitionFactory->create(transitionContext));
    lastSceneAt_ = now;
    started_ = true;

#ifdef DEBUG
    Serial.println("---");
    Serial.print("Region\t\t\t");
    Serial.println(spec_->regionName());
    Serial.print("Palette\t\t\t"); Serial.println(palette.name);
    Serial.print("Scene duration ms\t"); Serial.println(uint32_t(sceneDurationInSeconds_) * 1000);
    Serial.print("Fade duration ms\t"); Serial.println(spec_->transitionDurationInMillis);
    Serial.print("Effect\t\t\t"); Serial.println(effectFactory->name());
    Serial.print("Effect layout\t\t"); Serial.println(config.layoutName(effectLayout));
    Serial.print("Overlay\t\t\t"); Serial.println(overlayFactory->name());
    Serial.print("Overlay layout\t\t"); Serial.println(config.layoutName(overlayLayout));
    Serial.print("Transition\t\t"); Serial.println(transitionFactory->name());
    Serial.print("Transition layout\t"); Serial.println(config.layoutName(transitionLayout));
    Serial.println("---");
#endif
}

bool LightboxLayer::sceneDue(uint32_t now) const {
    return !started_ || uint32_t(now - lastSceneAt_) >= uint32_t(sceneDurationInSeconds_) * 1000;
}

void LightboxLayer::render(uint32_t now) {
    if (sceneDue(now)) changeScene(now, spec_->randomPalette());
    renderer_.render();
}
