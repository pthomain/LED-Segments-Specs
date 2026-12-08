// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain
#include "LightboxGroundProfile.h"
#include "config/LightboxBrightnessConfig.h"

LightboxGroundProfile::LightboxGroundProfile(uint16_t segmentIndex) {
    if (segmentIndex >= LIGHTBOX_GROUND_FRAMES.size()) return;
    const auto &ground = LIGHTBOX_GROUND_FRAMES[segmentIndex];
    if (ground.frameIndex >= LIGHTBOX_FRAME_LED_COUNTS.size()) return;
    const auto count = LIGHTBOX_FRAME_LED_COUNTS[ground.frameIndex];
    centreBrightness_ = lightboxGroundCentreBrightness(ground.frameIndex);
    if (ground.mode == LightboxGroundMode::ENDS) {
        const uint32_t total = uint32_t(ground.startCount) + ground.endCount;
        if (total > count) return;
        size_ = total;
        leftCount_ = ground.startCount;
        rightStart_ = leftCount_;
        rightCount_ = ground.endCount;
    } else if (ground.mode == LightboxGroundMode::WHOLE) {
        size_ = count;
        leftCount_ = (uint32_t(count) + 1) / 2;
        rightStart_ = leftCount_;
        // On the whole first loop, the sky window separates the two visible arms.
        for (const auto &sky : LIGHTBOX_SKY_FRAMES) {
            const uint32_t end = uint32_t(sky.startPixel) + LIGHTBOX_SKY_LENGTH;
            if (sky.frameIndex == ground.frameIndex && LIGHTBOX_SKY_LENGTH > 0 && end <= count) {
                leftCount_ = sky.startPixel;
                rightStart_ = end;
                break;
            }
        }
        rightCount_ = count - rightStart_;
    } else {
        return;
    }

    const uint16_t leftEdge = leftCount_ ? leftCount_ - 1 : 0;
    const uint16_t rightEdge = rightCount_ ? rightCount_ - 1 : 0;
    leftCorner_ = (uint32_t(leftEdge) + 1) / 2;
    rightCorner_ = (uint32_t(rightEdge) + 1) / 2;
    for (const auto &corners : LIGHTBOX_GROUND_CORNERS) {
        if (corners.frameIndex == ground.frameIndex) {
            leftCorner_ = corners.leftDistance < leftEdge ? corners.leftDistance : leftEdge;
            rightCorner_ = corners.rightDistance < rightEdge ? corners.rightDistance : rightEdge;
            break;
        }
    }
}

LightboxGroundPosition LightboxGroundProfile::position(uint16_t pixel) const {
    if (pixel >= size_) return {};
    if (pixel < leftCount_) {
        const uint16_t edge = leftCount_ - 1;
        return {true, true, pixel, leftCorner_, edge};
    }
    if (rightCount_ > 0 && pixel >= rightStart_) {
        const uint16_t relative = pixel - rightStart_;
        if (relative >= rightCount_) return {};
        const uint16_t distance = rightCount_ - 1 - relative;
        const uint16_t edge = rightCount_ - 1;
        return {true, true, distance, rightCorner_, edge};
    }
    return {true, false, 0, 0, 0}; // Hidden by Sky on a whole-loop frame.
}

namespace {
uint8_t interpolateMask(uint8_t start, uint8_t end, uint32_t step, uint32_t length) {
    if (length == 0 || step >= length) return end;
    // Round the final positive value, including on descending ramps.
    return (uint32_t(start) * (length - step) + uint32_t(end) * step + length / 2) / length;
}
}

uint8_t LightboxGroundProfile::brightnessMask(uint16_t pixel) const {
    const auto point = position(pixel);
    if (!point.valid) return 0;
    const auto centre = lightboxBrightnessMask(centreBrightness_);
    const auto corner = lightboxBrightnessMask(LIGHTBOX_GROUND_CORNER_BRIGHTNESS);
    const auto edge = lightboxBrightnessMask(LIGHTBOX_GROUND_EDGE_BRIGHTNESS);
    if (!point.onArm) return edge; // Hidden by Sky on the whole-loop frame.
    if (point.distance > point.cornerDistance) {
        return interpolateMask(corner, edge, point.distance - point.cornerDistance,
                               point.edgeDistance - point.cornerDistance);
    }
    // A calibrated corner keeps its exact level even in a degenerate short arm.
    if (point.distance == point.cornerDistance) return corner;
    if (leftCount_ == 0 || rightCount_ == 0) {
        return interpolateMask(centre, corner, point.distance, point.cornerDistance);
    }

    // Join the two red bottom arms across the strip wrap, then locate the real
    // midpoint of that calibrated span. Even-length spans have two peak pixels.
    const uint32_t count = uint32_t(leftCorner_) + rightCorner_ + 2;
    const uint32_t index = pixel < leftCount_
        ? uint32_t(rightCorner_) + 1 + point.distance
        : uint32_t(rightCorner_) - point.distance;
    const uint32_t centreLeft = (count - 1) / 2;
    const uint32_t centreRight = count / 2;
    if (index <= centreLeft) return interpolateMask(corner, centre, index, centreLeft);
    return interpolateMask(centre, corner, index - centreRight, count - 1 - centreRight);
}
