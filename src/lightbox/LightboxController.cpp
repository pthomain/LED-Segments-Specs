// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxController.h"
#include <algorithm>

LightboxController::LightboxController(bool starsOnly, bool starsEnabled)
    : ground_(LightboxRegion::GROUND), sky_(LightboxRegion::SKY),
      composition_(ground_.spec()), output_(composition_.nbLeds(), CRGB::Black),
      starsOnly_(starsOnly), starsEnabled_(starsOnly || starsEnabled) {
}

bool LightboxController::update(uint32_t now) {
    if (started_ && uint32_t(now - lastFrameAt_) < ground_.spec().refreshRateInMillis) return false;
    if (starsOnly_) {
        std::fill(output_.begin(), output_.end(), CRGB::Black);
    } else {
        if (ground_.sceneDue(now) || sky_.sceneDue(now)) {
            // One weighted draw supplies both regions, including the Rainbow entry.
            const auto &palette = ground_.spec().randomPalette();
            ground_.changeScene(now, palette);
            sky_.changeScene(now, palette);
        }
        ground_.render(now);
        sky_.render(now);
        composition_.compose(ground_.pixels(), sky_.pixels(), output_.data());
    }
    if (!started_) {
        startedAt_ = now;
#ifdef DEBUG
        Serial.print("Stars enabled\t"); Serial.println(starsEnabled_ ? "Yes" : "No");
        if (starsEnabled_) {
            if (LIGHTBOX_STARS_SPARKLE_ENABLED) {
                Serial.print("Stars mode\tRandom clusters ");
                Serial.print(LIGHTBOX_STARS_OFF_MILLIS); Serial.println("ms");
                Serial.print("Stars clusters\t"); Serial.println(LIGHTBOX_STARS_DARK_CLUSTERS);
                Serial.print("Stars cluster LEDs\t"); Serial.print(LIGHTBOX_STARS_CLUSTER_MIN_LEDS);
                Serial.print("-"); Serial.println(LIGHTBOX_STARS_CLUSTER_MAX_LEDS);
                Serial.print("Stars noise offset\t"); Serial.println(LIGHTBOX_STARS_SPARKLE_NOISE_OFFSET);
            } else {
                Serial.println("Stars mode\tNoise only");
            }
            Serial.print("Stars brightness\t"); Serial.print(lightboxStarsBrightness(LIGHTBOX_STARS_BRIGHTNESS_PERIOD_MILLIS / 2));
            Serial.print("-"); Serial.print(lightboxStarsBrightness(0));
            Serial.print(" / "); Serial.print(LIGHTBOX_STARS_BRIGHTNESS_PERIOD_MILLIS); Serial.println("ms");
            Serial.println("Stars base\tPalette noise");
            Serial.print("Stars palette\t"); Serial.println(lightboxStarsNoisePaletteName());
        }
        Serial.print("Display mode\t");
        Serial.println(starsOnly_ ? "Stars only" : starsEnabled_ ? "Ground/Sky/Stars" : "Ground/Sky only");
        if (!starsOnly_) {
            Serial.print("Sky enabled\t");
            Serial.println(LIGHTBOX_SKY_ENABLED ? "Yes" : "No");
            Serial.print("Sky extensions\t");
            Serial.println(LIGHTBOX_SKY_EXTENSIONS_VISIBLE ? "Visible" : "Hidden");
        }
#endif
    }
    if (starsEnabled_) {
        renderLightboxStars(starsState_, uint32_t(now - startedAt_), output_.data(),
                            output_.size(), LIGHTBOX_FRAME_LED_COUNTS[0]);
    }
    if (!startupFadeComplete_) {
        constexpr uint32_t duration = LIGHTBOX_STARTUP_FADE_MILLIS;
        static_assert(duration > 0);
        const uint32_t elapsed = now - startedAt_;
        if (elapsed >= duration) {
            // Completion is permanent, including after a later millis() rollover.
            startupFadeComplete_ = true;
        } else {
            // Every update starts from freshly rendered colours, so dimming is not cumulative.
            for (auto &pixel : output_) {
                pixel.r = (uint32_t(pixel.r) * elapsed + duration / 2) / duration;
                pixel.g = (uint32_t(pixel.g) * elapsed + duration / 2) / duration;
                pixel.b = (uint32_t(pixel.b) * elapsed + duration / 2) / duration;
            }
        }
    }
    lastFrameAt_ = now;
    started_ = true;
    return true;
}
