//  SPDX-License-Identifier: GPL-3.0-or-later
//  Copyright (C) 2023 Pierre Thomain

/*
 * This file is part of LED Segments.
 *
 * LED Segments is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * LED Segments is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with LED Segments. If not, see <https://www.gnu.org/licenses/>.
 */

#include "Arduino.h"
#include "lightbox/LightboxController.h"
#include "engine/utils/seed/SeedGenerator.h"
#include <algorithm>
#include <memory>

std::unique_ptr<LightboxController> display;

void setup() {
    Serial.begin(115200);
    delay(LIGHTBOX_START_DELAY_MILLIS);
    std::vector<uint8_t> entropyPins = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    entropyPins.erase(std::remove(entropyPins.begin(), entropyPins.end(), LightboxSpec::LED_PIN), entropyPins.end());
    LEDSegments::addEntropy(entropyPins);

    display = std::make_unique<LightboxController>();
    CFastLED::addLeds<WS2812, LightboxSpec::LED_PIN, LightboxSpec::RGB_ORDER>(display->leds(), display->nbLeds())
        .setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(display->brightness());
#ifdef DEBUG
    Serial.print("Output brightness\t"); Serial.println(display->brightness());
#endif
    FastLED.clear(true);
    if (display->update(millis())) FastLED.show();
}

void loop() {
    if (display->update(millis())) FastLED.show();
}
