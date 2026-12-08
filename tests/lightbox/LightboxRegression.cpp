// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pierre Thomain

#include "LightboxController.h"
#include "config/LightboxStartupConfig.h"
#include "config/LightboxPaletteConfig.h"
#include "engine/palette/StudioPalettes.h"
#include "LightboxStars.h"
#include "LightboxSkyProfile.h"
#include "effects/DepthTideEffect.h"
#include "overlays/LightboxBrightnessOverlay.h"
#include "config/LightboxBrightnessConfig.h"
#include "config/LightboxEffectConfig.h"
#include "effects/GroundCalibrationEffect.h"
#include "effects/GroundNoise2DEffect.h"
#include "effects/linear/gradient/GradientEffect.h"
#include "effects/linear/noise/NoiseEffect.h"
#include "effects/linear/swirl/SwirlEffect.h"
#include "effects/SkyNoise2DEffect.h"
#include "overlays/none/NoOverlay.h"
#include "transitions/fade/FadeTransition.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

using namespace LEDSegments;
static uint32_t clockMillis = 0;
extern "C" uint32_t millis() { return clockMillis; }
using Mask = std::array<bool, 226>;

static void expectedStartupFade(CRGB *pixels, size_t count, uint32_t elapsed) {
    if (elapsed >= 5000) return;
    for (size_t pixel = 0; pixel < count; ++pixel) {
        pixels[pixel].r = (uint32_t(pixels[pixel].r)*elapsed+2500)/5000;
        pixels[pixel].g = (uint32_t(pixels[pixel].g)*elapsed+2500)/5000;
        pixels[pixel].b = (uint32_t(pixels[pixel].b)*elapsed+2500)/5000;
    }
}

static Mask groundMask() {
    Mask mask{};
    for (const auto range : {std::pair{71,82}, {98,106}, {107,117},
                            {135,144}, {145,157}, {174,184}, {185,196}, {215,225}}) {
        for (int led = range.first; led <= range.second; ++led) mask[led] = true;
    }
    assert(std::count(mask.begin(), mask.end(), true) == 89);
    return mask;
}

static Mask skyMask() {
    Mask mask{};
    for (const auto range : {std::pair{83,97}, {118,134}, {158,173}, {197,214}}) {
        for (int led = range.first; led <= range.second; ++led) mask[led] = true;
    }
    assert(std::count(mask.begin(), mask.end(), true) == 66);
    return mask;
}

static Mask skyCoreMask() {
    Mask mask{};
    for (const auto range : {std::pair{86,95},{122,131},{161,170},{201,210}}) {
        for (int led = range.first; led <= range.second; ++led) mask[led] = true;
    }
    assert(std::count(mask.begin(),mask.end(),true) == 40);
    return mask;
}

static Mask skyVisibleMask() {
    static_assert(LIGHTBOX_SKY_ENABLED && LIGHTBOX_SKY_EXTENSIONS_VISIBLE);
    return skyMask();
}

static Mask groundRedMask() {
    Mask mask{};
    for (const auto range : {std::pair{71,75}, {105,106}, {107,111},
                            {142,144}, {145,149}, {182,184}, {185,189}, {222,225}}) {
        for (int led = range.first; led <= range.second; ++led) mask[led] = true;
    }
    assert(std::count(mask.begin(), mask.end(), true) == 32);
    return mask;
}

static std::array<uint8_t,226> groundBrightnessOracle() {
    std::array<uint8_t,226> result{};
    // Independent physical runs at output120: Frame3 peak255, other peaks213,
    // corners43 and edges21. Round each positive linear ramp to the nearest byte.
    const std::vector<std::pair<uint16_t,std::vector<uint8_t>>> runs = {
        {71,  {184,255,184,114,43,40,37,34,30,27,24,21}},
        {98,  {21,24,27,30,34,37,40,43,114}},
        {107, {213,213,156,100,43,39,36,32,28,25,21}},
        {135, {21,24,27,30,34,37,40,43,100,156}},
        {145, {213,213,156,100,43,40,38,35,32,29,27,24,21}},
        {174, {21,24,27,29,32,35,38,40,43,100,156}},
        {185, {213,171,128,86,43,40,37,34,30,27,24,21}},
        {215, {21,24,27,30,34,37,40,43,86,128,171}}
    };
    for (const auto &run : runs) {
        for (size_t pixel = 0; pixel < run.second.size(); ++pixel) result[run.first+pixel] = run.second[pixel];
    }
    return result;
}

static const std::array<uint16_t,4> skyStarts{83,118,158,197};
static const std::array<uint16_t,4> skySizes{15,17,16,18};
static const std::array<uint16_t,4> skyCoreStarts{86,122,161,201};

static std::array<uint8_t,226> skyBrightnessOracle() {
    // Independent physical runs: brightness5 gives mask11 across every
    // core and extension pixel, with no taper.
    const std::array<std::vector<uint8_t>,4> rows{{
        {11,11,11,11,11,11,11,11,11,11,11,11,11,11,11},
        {11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11},
        {11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11},
        {11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11}
    }};
    std::array<uint8_t,226> result{};
    for (size_t row=0; row<rows.size(); ++row) {
        assert(rows[row].size()==skySizes[row]);
        std::copy(rows[row].begin(),rows[row].end(),result.begin()+skyStarts[row]);
    }
    return result;
}

static bool samePalette(const CRGBPalette16 &a, const CRGBPalette16 &b) {
    for (uint8_t index = 0; index < 16; ++index) if (a[index] != b[index]) return false;
    return true;
}

// Full 48-byte fixtures are independent of the C++ catalog: retained Other/
// Vibrant JS bytes plus the six entries arrays in the approved Traditional JSON.
struct StudioFixture { const char *name; std::array<std::array<uint8_t,3>,16> rgb; };
static const std::array<StudioFixture,12> studioFixtures = {{
    {"Candlelight", {{{255,247,199},{255,241,192},{255,223,171},{255,197,139},{255,166,102},{255,135,65},{255,108,33},{255,90,12},{255,84,5},{255,90,12},{255,108,33},{255,135,65},{255,166,102},{255,197,139},{255,223,171},{255,241,192}}}},
    {"Frosted Night", {{{255,255,255},{245,246,247},{216,219,225},{173,179,192},{122,133,153},{72,86,114},{29,46,81},{0,20,59},{0,10,51},{0,20,59},{29,46,81},{72,86,114},{122,133,153},{173,179,192},{216,219,225},{245,246,247}}}},
    {"Mulled Wine", {{{255,219,148},{248,211,130},{229,187,107},{200,152,82},{166,110,59},{132,68,43},{103,32,34},{83,8,35},{77,0,45},{83,8,64},{103,32,87},{132,68,112},{166,110,134},{200,152,151},{229,187,160},{248,211,159}}}},
    {"Fir & Brass (Vibrant)", {{{0,62,17},{0,65,17},{0,75,19},{34,89,22},{82,106,25},{129,123,27},{169,138,30},{196,147,32},{206,151,32},{196,147,32},{169,138,30},{129,123,27},{82,106,25},{34,89,22},{0,75,19},{0,65,17}}}},
    {"Winter Dusk (Vibrant)", {{{0,22,53},{2,27,57},{15,41,68},{33,62,85},{55,86,104},{78,111,124},{96,131,141},{109,145,152},{113,150,156},{109,145,152},{96,131,141},{78,111,124},{55,86,104},{33,62,85},{15,41,68},{2,27,57}}}},
    {"Juniper Mist (Vibrant)", {{{27,53,44},{29,56,46},{37,65,51},{47,78,59},{60,93,68},{73,107,77},{83,120,85},{90,129,90},{93,132,92},{90,129,90},{83,120,85},{73,107,77},{60,93,68},{47,78,59},{37,65,51},{29,56,46}}}},
    {"Holly & Gold", {{{154,26,47},{183,43,51},{203,65,55},{210,90,58},{204,113,60},{184,131,61},{155,141,61},{121,142,59},{87,134,56},{57,117,52},{38,95,49},{31,70,45},{37,47,43},{56,29,42},{85,19,42},{119,18,44}}}},
    {"Velvet Ribbon", {{{176,30,54},{177,35,55},{180,48,56},{184,69,59},{188,92,62},{193,116,65},{197,137,68},{200,150,69},{201,155,70},{200,150,69},{197,137,68},{193,116,65},{188,92,62},{184,69,59},{180,48,56},{177,35,55}}}},
    {"Lantern Pine", {{{36,90,53},{42,92,54},{60,100,55},{87,110,58},{118,123,62},{150,135,65},{177,145,68},{195,153,69},{201,155,70},{195,153,69},{177,145,68},{150,135,65},{118,123,62},{87,110,58},{60,100,55},{42,92,54}}}},
    {"Midnight Bells", {{{25,46,89},{32,50,88},{51,62,86},{79,80,83},{113,100,80},{147,121,76},{175,139,73},{194,151,71},{201,155,70},{194,151,71},{175,139,73},{147,121,76},{113,100,80},{79,80,83},{51,62,86},{32,50,88}}}},
    {"Winter Berries", {{{176,30,54},{170,31,55},{154,32,59},{129,35,65},{100,38,72},{72,41,78},{47,44,84},{31,45,88},{25,46,89},{31,45,88},{47,44,84},{72,41,78},{100,38,72},{129,35,65},{154,32,59},{170,31,55}}}},
    {"Christmas Eve", {{{36,90,53},{1,66,59},{0,48,66},{0,36,74},{0,34,82},{13,42,88},{52,57,91},{96,79,91},{139,104,88},{174,128,83},{195,146,75},{201,158,67},{189,160,60},{162,152,54},{123,137,50},{79,115,50}}}}
}};

static size_t studioIndex(const String &name) {
    for (size_t index = 0; index < studioFixtures.size(); ++index) if (name == studioFixtures[index].name) return index;
    assert(false && "Palette outside the twelve-palette Studio catalog");
    return studioFixtures.size();
}

static void checkStudioPalette(const Palette &palette) {
    const auto &expected = studioFixtures[studioIndex(palette.name)].rgb;
    for (uint8_t pixel = 0; pixel < 16; ++pixel) {
        assert(palette.palette[pixel] == CRGB(expected[pixel][0],expected[pixel][1],expected[pixel][2]));
    }
}

static Params calmSwirlParams() {
    return {{uint8_t(SwirlEffect::PARAM_IS_REVERSIBLE), 0},
            {uint8_t(SwirlEffect::PARAM_SPEED_DIVIDER), 50}};
}

static size_t traditionalIndex(const String &name) {
    const std::array<const char *,6> names{"Holly & Gold","Velvet Ribbon","Lantern Pine","Midnight Bells","Winter Berries","Christmas Eve"};
    for (size_t index = 0; index < names.size(); ++index) if (name == names[index]) return index;
    assert(false && "Palette outside the active Traditional pool");
    return names.size();
}

static size_t vibrantIndex(const String &name) {
    const std::array<const char *,3> names{"Fir & Brass (Vibrant)","Winter Dusk (Vibrant)","Juniper Mist (Vibrant)"};
    for (size_t index = 0; index < names.size(); ++index) if (name == names[index]) return index;
    assert(false && "Palette outside the active three-choice Vibrant pool");
    return names.size();
}

static size_t sharedPaletteIndex(const String &name) {
    const std::array<const char *,11> names{
        "Fir & Brass (Vibrant)","Winter Dusk (Vibrant)","Juniper Mist (Vibrant)",
        "Holly & Gold","Velvet Ribbon",
        "Lantern Pine","Midnight Bells","Winter Berries","Christmas Eve","Mulled Wine","Rainbow"};
    for (size_t index=0; index<names.size(); ++index) if (name==names[index]) return index;
    assert(false && "Palette outside the shared eleven-choice pool");
    return names.size();
}

static void checkSharedPalette(const Palette &palette) {
    (void)sharedPaletteIndex(palette.name);
    if (palette.name == "Rainbow") {
        // Rainbow storage is TU-local; compare its public name and RGB bytes.
        const CRGBPalette16 expected(Rainbow_gp);
        assert(samePalette(palette.palette,expected));
    } else checkStudioPalette(palette);
}

static uint16_t seedForPaletteRejection() {
    random16_set_seed(9876);
    for (unsigned draw=0; draw<65536; ++draw) {
        const auto seed=random16_get_seed();
        if (random16()>=65400) return seed;
    }
    assert(false && "Full FastLED period must include the rejected palette tail");
    return 0;
}

static void fixedRolesAndPalettes() {
    static_assert(LIGHTBOX_PALETTES.size() == 11);
    LightboxSpec ground(LightboxRegion::GROUND), sky(LightboxRegion::SKY);
    assert(ground.brightness == 120 && sky.brightness == 5);
    assert(ground.region == LightboxRegion::GROUND && sky.region == LightboxRegion::SKY);
    assert(ground.layoutId() == LIGHTBOX_GROUND && sky.layoutId() == LIGHTBOX_SKY);
    assert(ground.chanceOfRainbow == 0 && sky.chanceOfRainbow == 0);
    assert(STUDIO_PALETTES.size() == studioFixtures.size());
    for (size_t index = 0; index < studioFixtures.size(); ++index) {
        assert(STUDIO_PALETTES[index].name == studioFixtures[index].name);
        checkStudioPalette(STUDIO_PALETTES[index]);
    }
    const std::array<const char *,3> vibrantNames{"Fir & Brass (Vibrant)","Winter Dusk (Vibrant)","Juniper Mist (Vibrant)"};
    const std::array<const char *,6> removedMutedNames{"Fir & Brass","Winter Dusk","Juniper Mist","Nordic Linen","Birch & Stone","Rosewood"};
    assert(STUDIO_SCANDI_VIBRANT_PALETTES.size() == 3 && STUDIO_TRADITIONAL_PALETTES.size() == 6);
    for (size_t index = 0; index < vibrantNames.size(); ++index) {
        const auto *vibrant = STUDIO_SCANDI_VIBRANT_PALETTES[index];
        assert(vibrant && vibrant->name == vibrantNames[index]);
        checkStudioPalette(*vibrant);
    }
    for (size_t index = 0; index < STUDIO_TRADITIONAL_PALETTES.size(); ++index) {
        const auto *traditional = STUDIO_TRADITIONAL_PALETTES[index];
        assert(traditional && traditionalIndex(traditional->name) == index);
        checkStudioPalette(*traditional);
    }
    for (const auto &palette : STUDIO_PALETTES) {
        for (const auto removed : {"Birch & Stone (Vibrant)","Nordic Linen (Vibrant)","Rosewood (Vibrant)"}) {
            assert(palette.name != removed);
        }
        for (const auto name : removedMutedNames) assert(palette.name != name);
    }
    unsigned totalWeight = 0;
    for (size_t index=0; index<LIGHTBOX_PALETTES.size(); ++index) {
        const auto &choice = LIGHTBOX_PALETTES[index];
        assert(choice.palette && sharedPaletteIndex(choice.palette->name)==index);
        assert(choice.weight == (index==10 ? 30 : 17));
        totalWeight += choice.weight;
        checkSharedPalette(*choice.palette);
    }
    assert(totalWeight == 200);
    assert(DepthTideEffect::factory->params().empty());
    const std::array<RenderableFactoryRef<CRGB>,4> groundFactories{
        GroundNoise2DEffect::factory,GradientEffect::factory,DepthTideEffect::factory,SwirlEffect::factory};
    const std::array<uint8_t,4> groundWeights{15,15,35,35};
    const auto &normalPalette=*STUDIO_TRADITIONAL_PALETTES.front();
    random16_set_seed(1234);
    for (unsigned selection = 0; selection < 512; ++selection) {
        for (const auto *spec : {&ground, &sky}) {
            const auto [effectLayout, effect, effectMirror] = spec->randomEffect(normalPalette);
            const auto [transitionLayout, transition, transitionMirror] = spec->config.randomTransition();
            const auto [overlayLayout, overlay, overlayMirror] = spec->config.randomOverlay();
            assert(effectLayout == spec->layoutId() && overlayLayout == spec->layoutId());
            assert(transitionLayout == LIGHTBOX_LEDS_IN_FRAME);
            const auto [factories, mirrors] = lightboxEffectSelectorForPalette(spec->layoutId(),normalPalette);
            if (spec->region == LightboxRegion::GROUND) {
                if (LIGHTBOX_GROUND_CALIBRATION) {
                    assert(effect==GroundCalibrationEffect::factory && factories.size()==1);
                    assert(factories[0].first==effect && factories[0].second==1);
                } else {
                    assert(std::find(groundFactories.begin(),groundFactories.end(),effect)!=groundFactories.end());
                    assert(factories.size()==groundFactories.size());
                    for (size_t index=0; index<groundFactories.size(); ++index) {
                        assert(factories[index].first==groundFactories[index]);
                        assert(factories[index].second==groundWeights[index]);
                    }
                }
            } else {
                assert(effect==SwirlEffect::factory || effect==SkyNoise2DEffect::factory);
                assert(factories.size()==2);
                unsigned swirlWeight=0, noiseWeight=0;
                for (const auto &entry : factories) {
                    if (entry.first==SwirlEffect::factory) swirlWeight+=entry.second;
                    else { assert(entry.first==SkyNoise2DEffect::factory); noiseWeight+=entry.second; }
                }
                assert(swirlWeight==1 && noiseWeight==1);
            }
            const auto params = spec->config.params(RenderableType::EFFECT,effect->id,effectLayout,effectMirror);
            if (effect == SwirlEffect::factory) assert(params == calmSwirlParams());
            else assert(params.empty());
            assert(transition == FadeTransition::factory && overlay == LightboxBrightnessOverlay::factory);
            assert(effectMirror == Mirror::NONE && transitionMirror == Mirror::NONE && overlayMirror == Mirror::NONE);
            const auto &palette = spec->randomPalette();
            checkSharedPalette(palette);
        }
    }
    // A full raw period contains65400 accepted values and136 rejected tail values.
    for (const auto *spec : {&ground,&sky}) {
        std::array<unsigned,11> counts{};
        random16_set_seed(1234);
        for (unsigned draw=0; draw<65400; ++draw) {
            const auto &palette = spec->randomPalette();
            ++counts[sharedPaletteIndex(palette.name)];
            checkSharedPalette(palette);
        }
        for (size_t index=0; index<counts.size(); ++index) assert(counts[index]==(index==10 ? 9810u : 5559u));
    }

    // Empty mirrors consume no RNG draw, so selections advance by two draws.
    // Complementary seeds cover both parity streams and the full 16-bit CDF.
    if (!LIGHTBOX_GROUND_CALIBRATION) {
        std::array<unsigned,4> counts{};
        for (const uint16_t seed : {uint16_t{24680},uint16_t{24681}}) {
            random16_set_seed(seed);
            for (unsigned draw=0; draw<32768; ++draw) {
                const auto [layout,effect,mirror]=ground.randomEffect(normalPalette);
                assert(layout==LIGHTBOX_GROUND && mirror==Mirror::NONE);
                const auto found=std::find(groundFactories.begin(),groundFactories.end(),effect);
                assert(found!=groundFactories.end());
                ++counts[static_cast<size_t>(found-groundFactories.begin())];
            }
        }
        const std::array<unsigned,4> expected{9831,9830,22938,22937};
        assert(counts==expected);
    }

    // Real Sky selection visits both equal-weight effects.
    std::array<unsigned,2> skyEffects{};
    random16_set_seed(24680);
    for (unsigned draw=0; draw<65536; ++draw) {
        const auto [layout,effect,mirror] = sky.randomEffect(normalPalette);
        assert(layout==LIGHTBOX_SKY && mirror==Mirror::NONE);
        assert(effect==SwirlEffect::factory || effect==SkyNoise2DEffect::factory);
        ++skyEffects[effect==SwirlEffect::factory ? 0 : 1];
    }
    assert(skyEffects[0]==32768 && skyEffects[1]==32768);

    // Rainbow retains the remaining weights without mutating normal tables.
    if (!LIGHTBOX_GROUND_CALIBRATION) {
        const std::array<RenderableFactoryRef<CRGB>,3> expected{
            GroundNoise2DEffect::factory,GradientEffect::factory,SwirlEffect::factory};
        const std::array<uint8_t,3> weights{15,15,35};
        const auto [filtered,mirrors]=lightboxEffectSelectorForPalette(LIGHTBOX_GROUND,RAINBOW_PALETTE);
        assert(filtered.size()==expected.size());
        for (size_t index=0; index<expected.size(); ++index) {
            assert(filtered[index].first==expected[index] && filtered[index].second==weights[index]);
        }
        std::array<unsigned,3> counts{};
        random16_set_seed(24680);
        for (unsigned draw=0; draw<65536; ++draw) {
            const auto [layout,effect,mirror]=ground.randomEffect(RAINBOW_PALETTE);
            assert(layout==LIGHTBOX_GROUND && mirror==Mirror::NONE && effect!=DepthTideEffect::factory);
            const auto found=std::find(expected.begin(),expected.end(),effect);
            assert(found!=expected.end());
            ++counts[static_cast<size_t>(found-expected.begin())];
        }
        assert(std::all_of(counts.begin(),counts.end(),[](unsigned count) { return count>0; }));
    }
    const auto [normalSky,normalMirrors]=lightboxEffectSelector(LIGHTBOX_SKY);
    const auto [rainbowSky,rainbowMirrors]=lightboxEffectSelectorForPalette(LIGHTBOX_SKY,RAINBOW_PALETTE);
    assert(rainbowSky==normalSky);
    skyEffects.fill(0);
    random16_set_seed(24680);
    for (unsigned draw=0; draw<65536; ++draw) {
        const auto [layout,effect,mirror]=sky.randomEffect(RAINBOW_PALETTE);
        assert(layout==LIGHTBOX_SKY && mirror==Mirror::NONE);
        assert(effect==SwirlEffect::factory || effect==SkyNoise2DEffect::factory);
        ++skyEffects[effect==SwirlEffect::factory ? 0 : 1];
    }
    assert(skyEffects[0]==32768 && skyEffects[1]==32768);

    // Independent spec calls share a raw stream, skipping the136 rejected values.
    const auto rejectionSeed = seedForPaletteRejection();
    std::array<uint16_t,1050> referenceDraws;
    random16_set_seed(rejectionSeed);
    for (auto &value : referenceDraws) value=random16();
    random16_set_seed(rejectionSeed);
    size_t cursor=0, rejected=0;
    const auto expectedChoice = [&]() {
        uint16_t value;
        do {
            assert(cursor<referenceDraws.size());
            value=referenceDraws[cursor++];
            if (value>=65400) ++rejected;
        } while (value>=65400);
        return std::min(size_t(value/5559),size_t{10});
    };
    bool differentChoices=false;
    for (size_t pair=0; pair<512; ++pair) {
        const auto expectedG=expectedChoice(), expectedS=expectedChoice();
        const auto &g=ground.randomPalette(), &s=sky.randomPalette();
        assert(sharedPaletteIndex(g.name)==expectedG && sharedPaletteIndex(s.name)==expectedS);
        checkSharedPalette(g); checkSharedPalette(s);
        differentChoices |= g.name!=s.name;
    }
    assert(differentChoices && rejected>0 && random16()==referenceDraws[cursor]);
    assert(ground.nbLeds() == 226 && sky.nbLeds() == 226);
    assert(ground.nbSegments(LIGHTBOX_GROUND) == 4 && sky.nbSegments(LIGHTBOX_SKY) == 4);
    assert(ground.maxSegmentSize() == 41 && sky.maxSegmentSize() == 41);
}

static RenderableContext depthContext(uint16_t layout, const Palette &palette, uint16_t segments = 4) {
    PolarCoordsMapper mapper;
    return {uint16_t(layout == LIGHTBOX_GROUND ? 24 : 18),segments,600,layout,palette,Mirror::NONE,{},mapper};
}

static void depthTideLandmarksAndGuards() {
    static_assert(sizeof(DepthTideEffect) <= sizeof(Effect<DepthTideEffect>)+8);
    const std::array<uint8_t,16> waveLevels{64,88,112,136,160,184,208,232,255,232,208,184,160,136,112,88};
    CRGBPalette16 wave(CRGB::Black);
    for (uint8_t pixel = 0; pixel < 16; ++pixel) wave[pixel] = CRGB(waveLevels[pixel],waveLevels[pixel],waveLevels[pixel]);
    const Palette palette(wave,"Depth landmark");
    DepthTideEffect ground(depthContext(LIGHTBOX_GROUND,palette)), sky(depthContext(LIGHTBOX_SKY,palette));
    assert(!ground.synchronizeProgressDuringTransition() && !sky.synchronizeProgressDuringTransition());
    const std::array<uint16_t,4> sizes{21,21,24,23};
    const std::array<fract16,5> progress{0,16384,32768,49152,65535};
    const std::array<std::array<uint8_t,4>,5> expected{{{255,160,64,160},{160,255,160,64},
        {64,160,255,160},{160,64,160,255},{255,160,64,160}}};
    for (size_t phase = 0; phase < progress.size(); ++phase) {
        for (uint16_t row = 0; row < 4; ++row) {
            std::array<CRGB,26> g; g.fill(CRGB::Green);
            std::array<CRGB,20> s; s.fill(CRGB::Green);
            ground.fillSegmentArray(g.data()+1,sizes[row],row,progress[phase],0);
            sky.fillSegmentArray(s.data()+1,skySizes[row],row,progress[phase],UINT32_MAX);
            const auto level = expected[phase][row];
            const CRGB color(level,level,level);
            for (uint16_t pixel = 1; pixel <= sizes[row]; ++pixel) assert(g[pixel] == color);
            for (uint16_t pixel = 1; pixel <= skySizes[row]; ++pixel) assert(s[pixel] == color);
            assert(g.front() == CRGB::Green && s.front() == CRGB::Green && s.back() == CRGB::Green);
            for (size_t pixel = sizes[row]+1; pixel < g.size(); ++pixel) assert(g[pixel] == CRGB::Green);
            for (size_t pixel = skySizes[row]+1; pixel < s.size(); ++pixel) assert(s[pixel] == CRGB::Green);
            const auto snapshot = g;
            ground.fillSegmentArray(g.data()+1,sizes[row],row,progress[phase],UINT32_MAX);
            assert(g == snapshot); // Progress, not elapsed time, determines the field.
        }
    }
    for (uint16_t row = 0; row < 4; ++row) {
        CRGB a,b,c;
        ground.fillSegmentArray(&a,1,row,0,0);
        ground.fillSegmentArray(&b,1,row,65535,0);
        ground.fillSegmentArray(&c,1,row,65534,0);
        assert(a == b && std::abs(int(a.r)-int(c.r)) <= 2);
    }
    // Every phase byte of each retained Vibrant palette stays lit; only the brightness
    // overlay changes intensity within a physical row.
    const auto &active = STUDIO_SCANDI_VIBRANT_PALETTES;
    for (const auto *colors : active) {
        DepthTideEffect effect(depthContext(LIGHTBOX_GROUND,*colors));
        for (uint16_t phase = 0; phase < 256; ++phase) for (uint16_t row = 0; row < 4; ++row) {
            CRGB pixel;
            effect.fillSegmentArray(&pixel,1,row,fract16(phase*256),0);
            assert(pixel != CRGB::Black);
        }
    }
    std::array<CRGB,27> guard; guard.fill(CRGB::Green);
    ground.fillSegmentArray(nullptr,21,0,0,0);
    ground.fillSegmentArray(guard.data()+1,0,0,0,0);
    ground.fillSegmentArray(guard.data()+1,22,0,0,0);
    ground.fillSegmentArray(guard.data()+1,25,2,0,0);
    ground.fillSegmentArray(guard.data()+1,21,4,0,0);
    ground.fillSegmentArray(guard.data()+1,21,UINT16_MAX,0,0);
    sky.fillSegmentArray(guard.data()+1,16,0,0,0);
    DepthTideEffect invalid(depthContext(999,palette)), shortContext(depthContext(LIGHTBOX_GROUND,palette,1));
    invalid.fillSegmentArray(guard.data()+1,1,0,0,0);
    shortContext.fillSegmentArray(guard.data()+1,1,1,0,0);
    assert(std::all_of(guard.begin(),guard.end(),[](const CRGB &pixel) { return pixel == CRGB::Green; }));
}

static void retainedSwirlLandmarks() {
    PolarCoordsMapper mapper;
    const RenderableContext context(16,4,300,LIGHTBOX_LEDS_IN_FRAME,RAINBOW_PALETTE,Mirror::NONE,calmSwirlParams(),mapper);
    SwirlEffect effect(context);
    std::array<CRGB,16> row;
    effect.fillSegmentArray(row.data(),16,0,0,0);
    assert(row[0] == ColorFromPalette(RAINBOW_PALETTE.palette,1));
    effect.fillSegmentArray(row.data(),16,0,0,100);
    assert(row[0] == ColorFromPalette(RAINBOW_PALETTE.palette,2));
    effect.fillSegmentArray(row.data(),16,1,0,100);
    assert(row[0] == ColorFromPalette(RAINBOW_PALETTE.palette,65));
    effect.fillSegmentArray(row.data(),16,0,0,12800);
    assert(row[0] == ColorFromPalette(RAINBOW_PALETTE.palette,1));
}

static void retainedGradientLandmarks() {
    PolarCoordsMapper mapper;
    const Params params{{uint8_t(GradientEffect::PARAM_COLOUR_START),100},
                        {uint8_t(GradientEffect::PARAM_DENSITY_VARIATION),0}};
    const RenderableContext context(16,1,300,LIGHTBOX_LEDS_IN_FRAME,RAINBOW_PALETTE,Mirror::NONE,params,mapper);
    GradientEffect effect(context);
    std::array<CRGB,18> guarded;
    guarded.fill(CRGB::Green);
    effect.fillSegmentArray(guarded.data()+1,16,0,0,0);
    const std::array<uint8_t,16> indices{100,115,131,147,163,179,195,211,227,243,3,19,35,51,67,83};
    for (size_t pixel = 0; pixel < 16; ++pixel) assert(guarded[pixel+1] == ColorFromPalette(RAINBOW_PALETTE.palette,indices[pixel]));
    assert(guarded.front() == CRGB::Green && guarded.back() == CRGB::Green);
    effect.fillSegmentArray(guarded.data()+1,16,0,32768,0);
    assert(guarded[1] == ColorFromPalette(RAINBOW_PALETTE.palette,228));
    effect.fillSegmentArray(guarded.data()+1,16,0,65535,0);
    assert(guarded[1] == ColorFromPalette(RAINBOW_PALETTE.palette,99));
    const auto snapshot = guarded;
    effect.fillSegmentArray(guarded.data()+1,0,0,0,0);
    assert(guarded == snapshot);
}

static void remainingFrameGeometry() {
    LightboxSpec geometry;
    const std::array<uint16_t,6> originalCounts{35,36,36,38,40,41};
    for (uint16_t frame = 0; frame < originalCounts.size(); ++frame) {
        assert(geometry.segmentSize(LIGHTBOX_LEDS_IN_FRAME, frame) == originalCounts[frame]);
    }
    const std::array<uint16_t,4> groundSizes{21,21,24,23};
    const auto groundOwned = groundMask(), skyOwned = skyMask();
    Mask mappedSky{};
    for (uint16_t row = 0; row < 4; ++row) {
        assert(geometry.segmentSize(LIGHTBOX_GROUND, row) == groundSizes[row]);
        assert(geometry.segmentSize(LIGHTBOX_SKY, row) == skySizes[row]);
        for (uint16_t pixel = 0; pixel < skySizes[row]; ++pixel) {
            unsigned calls = 0;
            geometry.mapLeds(LIGHTBOX_SKY, row, pixel, 0, [&](uint16_t led) {
                ++calls; assert(led == skyStarts[row]+pixel && led < 226);
                assert(!mappedSky[led] && !groundOwned[led]); mappedSky[led] = true;
            });
            assert(calls == 1);
        }
        unsigned invalid = 0;
        geometry.mapLeds(LIGHTBOX_SKY,row,skySizes[row],0,[&](uint16_t) { ++invalid; });
        geometry.mapLeds(LIGHTBOX_SKY,row,UINT16_MAX,0,[&](uint16_t) { ++invalid; });
        assert(invalid == 0);
    }
    assert(mappedSky == skyOwned);
    for (size_t led = 0; led < 226; ++led) {
        assert(!(groundOwned[led] && skyOwned[led]));
        assert((groundOwned[led] || skyOwned[led]) == (led >= 71));
    }
    unsigned invalidCalls = 0;
    auto invalid = [&](uint16_t) { ++invalidCalls; };
    assert(geometry.nbSegments(999) == 0 && geometry.segmentSize(999, 0) == 0);
    geometry.mapLeds(999, 0, 0, 0, invalid);
    assert(geometry.segmentSize(LIGHTBOX_GROUND, 4) == 0 && geometry.segmentSize(LIGHTBOX_SKY, 4) == 0);
    geometry.mapLeds(LIGHTBOX_GROUND, 4, 0, 0, invalid);
    geometry.mapLeds(LIGHTBOX_SKY, 4, 0, 0, invalid);
    assert(invalidCalls == 0);
}

static std::vector<uint16_t> starsClusterLengths(const CRGB *pixels, uint16_t count = 35) {
    if (count == 0) return {};
    uint16_t lit = 0;
    while (lit < count && pixels[lit] == CRGB::Black) ++lit;
    if (lit == count) return {count};
    std::vector<uint16_t> lengths;
    uint16_t run = 0;
    // Start at a lit pixel so a wrapped cluster is counted exactly once.
    for (uint32_t step = 1; step <= count; ++step) {
        const auto pixel = (uint32_t(lit)+step)%count;
        if (pixels[pixel] == CRGB::Black) ++run;
        else if (run != 0) { lengths.push_back(run); run = 0; }
    }
    assert(run == 0);
    return lengths;
}

static std::vector<uint16_t> starsDarkPixels(const CRGB *pixels, uint16_t count = 35) {
    std::vector<uint16_t> dark;
    for (uint16_t pixel = 0; pixel < count; ++pixel) {
        assert(pixels[pixel] == CRGB::Black || pixels[pixel].b > 0);
        if (pixels[pixel] == CRGB::Black) dark.push_back(pixel);
    }
    if (!dark.empty()) {
        const auto lengths = starsClusterLengths(pixels,count);
        const uint16_t expectedClusters = count == 2 ? 1 : std::min(uint16_t{3},uint16_t(count/3));
        assert(lengths.size() == expectedClusters);
        for (auto length : lengths) assert(length >= 2 && length <= 4);
        // Multiple visible clusters are separated by at least one lit LED.
        if (lengths.size() > 1) assert(dark.size()+lengths.size() <= count);
    }
    return dark;
}

static void starsBrightnessHasGentlePeriodicBounds() {
    static_assert(LIGHTBOX_STARS_BRIGHTNESS_SWING == 10 && LIGHTBOX_STARS_BRIGHTNESS_PERIOD_MILLIS == 4000);
    assert(lightboxStarsBrightness(0) == 100 && lightboxStarsBrightness(1000) == 95);
    assert(lightboxStarsBrightness(2000) == 90 && lightboxStarsBrightness(3000) == 95);
    assert(lightboxStarsBrightness(4000) == 100);
    std::array<bool,11> levels{};
    auto previous = lightboxStarsBrightness(0);
    for (uint32_t elapsed = 0; elapsed < 4000; ++elapsed) {
        const auto level = lightboxStarsBrightness(elapsed);
        assert(level >= 90 && level <= 100 && std::abs(int(level)-int(previous)) <= 1);
        assert(level == lightboxStarsBrightness(elapsed+4000));
        levels[level-90] = true; previous = level;
    }
    assert(std::all_of(levels.begin(),levels.end(),[](bool value) { return value; }));
}

static void starsClustersAtExactBoundaries() {
    static_assert(LIGHTBOX_STARS_GAP_MILLIS == 200 && LIGHTBOX_STARS_OFF_MILLIS == 200);
    static_assert(LIGHTBOX_STARS_DARK_CLUSTERS == 3 && LIGHTBOX_STARS_CLUSTER_MIN_LEDS == 2
                  && LIGHTBOX_STARS_CLUSTER_MAX_LEDS == 4);
    static_assert(LIGHTBOX_STARS_SPARKLE_ENABLED && LIGHTBOX_STARS_SPARKLE_NOISE_OFFSET == 32768);
    static_assert(LIGHTBOX_STARS_NOISE_SCALE == 64 && LIGHTBOX_STARS_NOISE_SPEED_DIVIDER == 40
                  && LIGHTBOX_STARS_NOISE_DRIFT_DIVIDER == 4);
    const auto &palette = lightboxStarsNoisePalette();
    assert(&palette == &STUDIO_FROSTED_NIGHT_PALETTE.palette);
    assert(String(lightboxStarsNoisePaletteName()) == "Frosted Night");
    checkStudioPalette(STUDIO_FROSTED_NIGHT_PALETTE);
    auto sample = [](LightboxStarsState &state, uint32_t elapsed) {
        std::array<CRGB,35> result;
        result.fill(CRGB::Green);
        renderLightboxStars(state, elapsed, result.data(), result.size(), 35, true);
        return result;
    };
    random16_set_seed(2468);
    LightboxStarsState state;
    const auto white = sample(state, 0);
    assert(starsDarkPixels(white.data()).empty());
    assert(starsDarkPixels(sample(state, 199).data()).empty());
    const auto firstOff = sample(state, 200);
    assert(!starsDarkPixels(firstOff.data()).empty());
    assert(starsDarkPixels(sample(state, 300).data()) == starsDarkPixels(firstOff.data()));
    assert(starsDarkPixels(sample(state, 399).data()) == starsDarkPixels(firstOff.data()));
    assert(starsDarkPixels(sample(state, 400).data()).empty() && starsDarkPixels(sample(state, 599).data()).empty());
    assert(!starsDarkPixels(sample(state, 600).data()).empty());
    assert(starsDarkPixels(sample(state, 800).data()).empty());

    // Only the current skipped-to off phase selects clusters; missed cycles are not replayed.
    random16_set_seed(42); LightboxStarsState skipped;
    random16_set_seed(42); LightboxStarsState ordinary;
    assert(starsDarkPixels(sample(skipped, 0).data()).empty() && starsDarkPixels(sample(ordinary, 0).data()).empty());
    assert(!starsDarkPixels(sample(skipped, 1500000200).data()).empty());
    assert(!starsDarkPixels(sample(ordinary, 200).data()).empty());
    assert(!starsDarkPixels(sample(skipped, 1500000399).data()).empty());
    assert(starsDarkPixels(sample(skipped, 1500000400).data()).empty());

    // The full elapsed timeline crosses UINT32_MAX between these hardcoded boundaries.
    LightboxStarsState wrapped;
    assert(starsDarkPixels(sample(wrapped, 0).data()).empty());
    assert(starsDarkPixels(sample(wrapped, UINT32_MAX-400).data()).empty());
    assert(starsDarkPixels(sample(wrapped, UINT32_MAX).data()).empty());
    assert(starsDarkPixels(sample(wrapped, 103).data()).empty());
    const auto wrapOff = sample(wrapped, 104);
    assert(!starsDarkPixels(wrapOff.data()).empty());
    assert(starsDarkPixels(sample(wrapped, 303).data()) == starsDarkPixels(wrapOff.data()));
    assert(starsDarkPixels(sample(wrapped, 304).data()).empty());

    // Every LED can participate, including a cluster crossing the cyclic34/0 seam.
    // Independent raw-field construction skips the private selector seed.
    // Real noise/palette primitives provide the base oracle; masking stays observable.
    random16_set_seed(12345); (void)random16();
    LightboxNoiseField referenceBase(64, 1, 40);
    random16_set_seed(12345);
    LightboxStarsState coverage;
    std::array<bool,35> seen{};
    bool sawWrap = false, baseChangedWithinOff = false, sawColoredBase = false;
    std::array<bool,5> observedClusterSizes{};
    const auto checkBase = [&](const std::array<CRGB,35> &row, uint32_t elapsed) {
        referenceBase.latchTime(elapsed);
        for (uint16_t pixel = 0; pixel < 35; ++pixel) {
            const auto raw = ColorFromPalette(palette, referenceBase.sample(pixel, 0, 0, uint16_t(elapsed/4)),
                                             255, LINEARBLEND_NOWRAP);
            const uint8_t level = (uint32_t(lightboxStarsBrightness(elapsed))*255+60)/120;
            const CRGB expected(uint16_t(raw.r)*level/255,uint16_t(raw.g)*level/255,uint16_t(raw.b)*level/255);
            assert(expected != CRGB::Black && expected.b > 0);
            if (row[pixel] != CRGB::Black) assert(row[pixel] == expected);
            sawColoredBase |= expected.r != expected.g || expected.g != expected.b;
        }
    };
    for (uint32_t cycle = 0; cycle < 512; ++cycle) {
        const auto row = sample(coverage, cycle*400+200);
        checkBase(row, cycle*400+200);
        const auto dark = starsDarkPixels(row.data());
        assert(!dark.empty());
        for (auto length : starsClusterLengths(row.data())) observedClusterSizes[length] = true;
        for (auto pixel : dark) seen[pixel] = true;
        sawWrap |= row.front() == CRGB::Black && row.back() == CRGB::Black;
        const auto later = sample(coverage, cycle*400+399);
        checkBase(later, cycle*400+399);
        assert(starsDarkPixels(later.data()) == dark);
        for (uint16_t pixel = 0; pixel < 35; ++pixel) {
            if (row[pixel] != CRGB::Black) baseChangedWithinOff |= row[pixel] != later[pixel];
        }
        const auto gap = sample(coverage, cycle*400+400);
        checkBase(gap, cycle*400+400);
        assert(starsDarkPixels(gap.data()).empty());
    }
    assert(sawWrap && std::all_of(seen.begin(), seen.end(), [](bool value) { return value; }));
    assert(baseChangedWithinOff && sawColoredBase);
    assert(observedClusterSizes[2] && observedClusterSizes[3] && observedClusterSizes[4]);

    // A separate offset field changes only the mask. Palette colours and both
    // private streams remain independent of unrelated global RNG draws.
    random16_set_seed(6174); LightboxStarsState shifted(32768);
    random16_set_seed(6174); LightboxStarsState unshifted(0);
    random16_set_seed(6174); LightboxStarsState plain(32768);
    random16_set_seed(6174); LightboxStarsState independent(32768);
    bool differentMasks = false;
    for (uint32_t cycle = 0; cycle < 64; ++cycle) {
        std::vector<uint16_t> earlierShifted, earlierUnshifted;
        for (const uint32_t phase : {uint32_t{0},uint32_t{200},uint32_t{399}}) {
            const auto elapsed = cycle*400+phase;
            std::array<CRGB,35> base, a, b, control;
            renderLightboxStars(plain,elapsed,base.data(),base.size(),35,false);
            renderLightboxStars(shifted,elapsed,a.data(),a.size(),35);
            for (unsigned draw = 0; draw < 17; ++draw) (void)random16();
            renderLightboxStars(independent,elapsed,control.data(),control.size(),35);
            renderLightboxStars(unshifted,elapsed,b.data(),b.size(),35);
            assert(a == control);
            const auto darkA = starsDarkPixels(a.data()), darkB = starsDarkPixels(b.data());
            if (phase == 0) assert(a == base && b == base && darkA.empty());
            else {
                assert(!darkA.empty() && !darkB.empty());
                differentMasks |= darkA != darkB;
                if (phase == 200) { earlierShifted = darkA; earlierUnshifted = darkB; }
                else assert(darkA == earlierShifted && darkB == earlierUnshifted);
            }
            for (uint16_t pixel = 0; pixel < 35; ++pixel) {
                assert(base[pixel] != CRGB::Black);
                if (a[pixel] != CRGB::Black) assert(a[pixel] == base[pixel]);
                if (b[pixel] != CRGB::Black) assert(b[pixel] == base[pixel]);
            }
        }
    }
    assert(differentMasks);

    LightboxStarsState bounds;
    std::array<CRGB,38> guarded;
    guarded.fill(CRGB::Green);
    renderLightboxStars(bounds, 0, guarded.data()+1, 0, 35, true);
    renderLightboxStars(bounds, 0, guarded.data()+1, 37, 0, true);
    assert(std::all_of(guarded.begin(), guarded.end(), [](const CRGB &pixel) { return pixel == CRGB::Green; }));
    renderLightboxStars(bounds, 0, guarded.data()+1, 37, 35, true);
    assert(guarded.front() == CRGB::Green && guarded[36] == CRGB::Green && guarded.back() == CRGB::Green);
    assert(starsDarkPixels(guarded.data()+1, 35).empty());
    guarded.fill(CRGB::Green);
    renderLightboxStars(bounds, 200, guarded.data()+1, 1, 35, true);
    assert(starsDarkPixels(guarded.data()+1, 1).empty()); // No full cluster fits.
    for (size_t pixel = 2; pixel < guarded.size(); ++pixel) assert(guarded[pixel] == CRGB::Green);
    guarded.fill(CRGB::Green);
    renderLightboxStars(bounds, 400, guarded.data()+1, 10, 35, true);
    assert(starsDarkPixels(guarded.data()+1, 10).empty());
    for (size_t pixel = 11; pixel < guarded.size(); ++pixel) assert(guarded[pixel] == CRGB::Green);
    // Resizing during one off phase must retain disjointness and adapt density.
    const std::array<uint16_t,12> sizes{0,1,2,3,4,5,6,7,8,35,3,35};
    const std::array<size_t,12> minDark{0,0,2,2,2,2,4,4,4,6,2,6};
    const std::array<size_t,12> maxDark{0,0,2,3,4,4,4,5,6,12,3,12};
    const std::array<size_t,12> expectedClusters{0,0,1,1,1,1,2,2,2,3,1,3};
    for (size_t index = 0; index < sizes.size(); ++index) {
        guarded.fill(CRGB::Green);
        renderLightboxStars(bounds, 600, guarded.data()+1, sizes[index], 35, true);
        const auto dark = starsDarkPixels(guarded.data()+1,sizes[index]);
        assert(dark.size() >= minDark[index] && dark.size() <= maxDark[index]);
        assert(starsClusterLengths(guarded.data()+1,sizes[index]).size() == expectedClusters[index]);
        assert(guarded.front() == CRGB::Green);
        for (size_t pixel = sizes[index]+1; pixel < guarded.size(); ++pixel) assert(guarded[pixel] == CRGB::Green);
    }
}

static RenderableContext skyNoiseContext(uint16_t scaleX = 64, uint16_t scaleY = 64, uint16_t speed = 40) {
    PolarCoordsMapper mapper;
    return {10, 4, 300, LIGHTBOX_SKY, RAINBOW_PALETTE, Mirror::NONE,
            {{SkyNoise2DEffect::PARAM_SCALE_X, scaleX},
             {SkyNoise2DEffect::PARAM_SCALE_Y, scaleY},
             {SkyNoise2DEffect::PARAM_SPEED_DIVIDER, speed}}, mapper};
}

using SkyGrid = std::array<std::array<CRGB,10>,4>;
static SkyGrid sampleSky(SkyNoise2DEffect &effect, unsigned long elapsed = 0) {
    SkyGrid result{};
    for (uint16_t row = 0; row < result.size(); ++row) {
        effect.fillSegmentArray(result[row].data(), result[row].size(), row, 0, elapsed);
    }
    return result;
}

static void skyNoiseSamplesTwoDimensionsAndOneTime() {
    const auto defaults = SkyNoise2DEffect::factory->params();
    assert(defaults == skyNoiseContext().parameters);
    random16_set_seed(2468);
    SkyNoise2DEffect effect(skyNoiseContext());
    effect.beforeFrame(0, 1250);
    const auto grid = sampleSky(effect);
    bool columnsVary = false, rowsVary = false;
    for (size_t row = 0; row < grid.size(); ++row) {
        for (size_t column = 1; column < grid[row].size(); ++column) {
            columnsVary |= grid[row][column] != grid[row][0];
        }
        if (row > 0) rowsVary |= grid[row] != grid[0];
    }
    assert(columnsVary && rowsVary);
    // Per-row elapsed values and progress cannot move the already latched field.
    assert(grid == sampleSky(effect, UINT32_MAX));
    effect.beforeFrame(65535, 1250);
    assert(grid == sampleSky(effect));
    effect.beforeFrame(0, 11490);
    assert(grid != sampleSky(effect));

    // Same physical Y offset despite the disabled physical frame 2:
    // physical row 4 at spacing 64 equals physical row 2 at spacing 128.
    random16_set_seed(12345); SkyNoise2DEffect spacing64(skyNoiseContext());
    random16_set_seed(12345); SkyNoise2DEffect spacing128(skyNoiseContext(64, 128));
    spacing64.beforeFrame(0, 500); spacing128.beforeFrame(0, 500);
    assert(sampleSky(spacing64)[2] == sampleSky(spacing128)[0]);

    random16_set_seed(42); SkyNoise2DEffect zero(skyNoiseContext(0, 0, 0));
    random16_set_seed(42); SkyNoise2DEffect one(skyNoiseContext(1, 1, 1));
    zero.beforeFrame(0, 1000); one.beforeFrame(0, 1000);
    assert(sampleSky(zero) == sampleSky(one));
    std::array<CRGB,12> guarded;
    guarded.fill(CRGB::White);
    effect.fillSegmentArray(guarded.data()+1, 0, 0, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 10, 4, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 10, UINT16_MAX, 0, 0);
    assert(std::all_of(guarded.begin(), guarded.end(), [](const CRGB &pixel) { return pixel == CRGB::White; }));
    effect.fillSegmentArray(guarded.data()+1, 10, 0, 0, 0);
    assert(guarded.front() == CRGB::White && guarded.back() == CRGB::White);

    // Large positive coordinates exercise widened products and 16-bit wrapping.
    random16_set_seed(77); SkyNoise2DEffect wide(skyNoiseContext(UINT16_MAX, UINT16_MAX, 1));
    std::vector<CRGB> large(UINT16_MAX+size_t{2}, CRGB::White);
    wide.beforeFrame(0, UINT32_MAX);
    wide.fillSegmentArray(large.data()+1, UINT16_MAX, 3, 0, 0);
    assert(large.front() == CRGB::White && large.back() == CRGB::White);
}

static RenderableContext groundNoiseContext(uint16_t scaleX = 64, uint16_t scaleY = 64,
                                           uint16_t speed = 40, uint16_t width = 35) {
    PolarCoordsMapper mapper;
    return {width, 4, 300, LIGHTBOX_GROUND, RAINBOW_PALETTE, Mirror::NONE,
            {{GroundNoise2DEffect::PARAM_SCALE_X, scaleX},
             {GroundNoise2DEffect::PARAM_SCALE_Y, scaleY},
             {GroundNoise2DEffect::PARAM_SPEED_DIVIDER, speed}}, mapper};
}

static std::vector<CRGB> sampleGround(GroundNoise2DEffect &effect, uint16_t size,
                                      uint16_t row = 0, unsigned long elapsed = 0) {
    std::vector<CRGB> pixels(size);
    effect.fillSegmentArray(pixels.data(), size, row, 0, elapsed);
    return pixels;
}

static void groundNoiseCropsOneFullWidthField() {
    assert(GroundNoise2DEffect::factory->params() == groundNoiseContext().parameters);
    random16_set_seed(2468);
    GroundNoise2DEffect effect(groundNoiseContext());
    effect.beforeFrame(0, 1250);
    // Sample one physical depth at different widths: shorter rows retain the
    // full field's spacing and take its centre, rather than stretching it.
    const auto full = sampleGround(effect, 35, 1);
    const auto row21 = sampleGround(effect, 21, 1), row23 = sampleGround(effect, 23, 1);
    assert(std::equal(row21.begin(), row21.end(), full.begin()+7));
    assert(std::equal(row23.begin(), row23.end(), full.begin()+6));
    assert(std::any_of(full.begin()+1, full.end(), [&](const CRGB &pixel) { return pixel != full[0]; }));
    bool rowsVary = false;
    for (uint16_t row = 0; row < 4; ++row) rowsVary |= sampleGround(effect, 35, row) != full;
    assert(rowsVary);
    assert(full == sampleGround(effect, 35, 1, UINT32_MAX));
    effect.beforeFrame(65535, 1250);
    assert(full == sampleGround(effect, 35, 1));
    effect.beforeFrame(0, 11490);
    assert(full != sampleGround(effect, 35, 1));

    // Width 24 starts at X=5.5 in the 35-wide field. With half the scale,
    // width 13 starts at X=11: both offsets occupy the same noise coordinate.
    random16_set_seed(12345); GroundNoise2DEffect scale64(groundNoiseContext());
    random16_set_seed(12345); GroundNoise2DEffect scale32(groundNoiseContext(32));
    scale64.beforeFrame(0, 500); scale32.beforeFrame(0, 500);
    const auto row24 = sampleGround(scale64, 24, 3), row13 = sampleGround(scale32, 13, 3);
    for (uint16_t pixel = 0; pixel < 7; ++pixel) assert(row24[pixel] == row13[pixel*2]);

    // Full-width Ground and uncropped Sky use the same coordinate/time field.
    random16_set_seed(9876); GroundNoise2DEffect ground(groundNoiseContext());
    random16_set_seed(9876); SkyNoise2DEffect sky(skyNoiseContext());
    ground.beforeFrame(0, 1000); sky.beforeFrame(0, 1000);
    std::array<CRGB,35> skyRow;
    sky.fillSegmentArray(skyRow.data(), skyRow.size(), 3, 0, UINT32_MAX);
    const auto groundRow = sampleGround(ground, 35, 3);
    assert(std::equal(groundRow.begin(), groundRow.end(), skyRow.begin()));

    random16_set_seed(42); GroundNoise2DEffect zero(groundNoiseContext(0, 0, 0));
    random16_set_seed(42); GroundNoise2DEffect one(groundNoiseContext(1, 1, 1));
    zero.beforeFrame(0, 1000); one.beforeFrame(0, 1000);
    assert(sampleGround(zero, 24, 3) == sampleGround(one, 24, 3));
    std::array<CRGB,38> guarded;
    guarded.fill(CRGB::White);
    effect.fillSegmentArray(guarded.data()+1, 0, 0, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 36, 0, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 35, 4, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 35, UINT16_MAX, 0, 0);
    GroundNoise2DEffect empty(groundNoiseContext(64, 64, 40, 0));
    empty.fillSegmentArray(guarded.data()+1, 1, 0, 0, 0);
    assert(std::all_of(guarded.begin(), guarded.end(), [](const CRGB &pixel) { return pixel == CRGB::White; }));
    effect.fillSegmentArray(guarded.data()+1, 35, 0, 0, 0);
    assert(guarded.front() == CRGB::White && guarded[36] == CRGB::White && guarded.back() == CRGB::White);
}

static void groundCalibrationMarksExactPhysicalCorners() {
    assert(GroundCalibrationEffect::factory->params().empty());
    LightboxSpec spec;
    PolarCoordsMapper mapper;
    const Palette green{CRGBPalette16(CRGB::Green), "Green"};
    const RenderableContext context(24, 4, 300, LIGHTBOX_GROUND, green, Mirror::NONE, {}, mapper);
    GroundCalibrationEffect effect(context);
    const auto owned = groundMask(), red = groundRedMask();
    std::array<CRGB,226> physical;
    physical.fill(CRGB::Black);
    for (uint16_t segment = 0; segment < 4; ++segment) {
        const auto size = spec.segmentSize(LIGHTBOX_GROUND, segment);
        std::vector<CRGB> row(size+2, CRGB::White);
        effect.fillSegmentArray(row.data()+1, size, segment, 0, 0);
        const auto snapshot = row;
        effect.beforeFrame(65535, UINT32_MAX);
        effect.fillSegmentArray(row.data()+1, size, segment, 65535, UINT32_MAX);
        assert(row == snapshot && row.front() == CRGB::White && row.back() == CRGB::White);
        for (uint16_t pixel = 0; pixel < size; ++pixel) {
            spec.mapLeds(LIGHTBOX_GROUND, segment, pixel, 0,
                         [&](uint16_t led) { physical[led] = row[pixel+1]; });
        }
    }
    unsigned reds = 0, blues = 0;
    for (uint16_t led = 0; led < physical.size(); ++led) {
        assert(physical[led] == (red[led] ? CRGB::Red : owned[led] ? CRGB::Blue : CRGB::Black));
        reds += physical[led] == CRGB::Red;
        blues += physical[led] == CRGB::Blue;
    }
    assert(reds == 32 && blues == 57);
    std::array<CRGB,37> guarded;
    guarded.fill(CRGB::White);
    effect.fillSegmentArray(guarded.data()+1, 0, 0, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 36, 0, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 22, 1, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 35, 4, 0, 0);
    effect.fillSegmentArray(guarded.data()+1, 35, UINT16_MAX, 0, 0);
    assert(std::all_of(guarded.begin(), guarded.end(), [](const CRGB &pixel) { return pixel == CRGB::White; }));
}

static void brightnessOverlayFollowsPhysicalAnchors() {
    static_assert(LIGHTBOX_SKY_ENABLED && LIGHTBOX_SKY_EXTENSIONS_VISIBLE);
    assert(LightboxBrightnessOverlay::factory->params().empty());
    assert(LIGHTBOX_GROUND_CENTRE_BRIGHTNESS == 100 && LIGHTBOX_GROUND_MAX_BRIGHTNESS == 120);
    assert(lightboxGroundCentreBrightness(2) == 120);
    for (const uint16_t frame : {uint16_t{0},uint16_t{1},uint16_t{3},uint16_t{4},uint16_t{5},uint16_t{UINT16_MAX}}) {
        assert(lightboxGroundCentreBrightness(frame) == 100);
    }
    assert(lightboxBrightnessMask(120) == 255 && lightboxBrightnessMask(100) == 213
           && lightboxBrightnessMask(20) == 43 && lightboxBrightnessMask(10) == 21
           && lightboxBrightnessMask(5) == 11);
    assert(lightboxBrightnessMask(0) == 0 && lightboxBrightnessMask(255) == 255);
    LightboxSpec spec;
    PolarCoordsMapper mapper;
    const auto expected = groundBrightnessOracle();
    const RenderableContext groundContext(24, 4, 300, LIGHTBOX_GROUND, NO_PALETTE, Mirror::NONE, {}, mapper);
    const RenderableContext skyContext(18, 4, 300, LIGHTBOX_SKY, NO_PALETTE, Mirror::NONE, {}, mapper);
    LightboxBrightnessOverlay ground(groundContext), sky(skyContext);
    assert(ground.renderableOperation() == RenderableOperation::OVERLAY_MULTIPLY);
    assert(sky.renderableOperation() == RenderableOperation::OVERLAY_MULTIPLY);
    std::array<uint8_t,226> actual{}, actualSky{};
    const auto expectedSky = skyBrightnessOracle();
    for (uint16_t segment = 0; segment < 4; ++segment) {
        const auto size = spec.segmentSize(LIGHTBOX_GROUND, segment);
        const LightboxGroundProfile profile(segment);
        assert(profile.size() == size && profile.brightnessMask(size) == 0 && profile.brightnessMask(UINT16_MAX) == 0);
        std::vector<CRGB> row(size+2, CRGB::White);
        ground.fillSegmentArray(row.data()+1, size, segment, 0, 0);
        const auto snapshot = row;
        ground.fillSegmentArray(row.data()+1, size, segment, 65535, UINT32_MAX);
        assert(row == snapshot && row.front() == CRGB::White && row.back() == CRGB::White);
        for (uint16_t pixel = 0; pixel < size; ++pixel) {
            const auto mask = row[pixel+1];
            assert(mask.r == mask.g && mask.g == mask.b);
            spec.mapLeds(LIGHTBOX_GROUND, segment, pixel, 0,
                         [&](uint16_t led) { actual[led] = mask.r; });
        }
        const auto skySize = skySizes[segment];
        const LightboxSkyProfile skyProfile(segment);
        assert(skyProfile.size() == skySize);
        const std::array<uint16_t,4> localStarts{12,11,13,12};
        assert(skyProfile.startPixel() == localStarts[segment]);
        assert(skyProfile.brightnessMask(skySize) == 0 && skyProfile.brightnessMask(UINT16_MAX) == 0);
        std::vector<CRGB> skyRow(skySize+2, CRGB::White);
        sky.fillSegmentArray(skyRow.data()+1,skySize,segment,0,0);
        const auto skySnapshot = skyRow;
        sky.fillSegmentArray(skyRow.data()+1,skySize,segment,65535,UINT32_MAX);
        assert(skyRow == skySnapshot && skyRow.front() == CRGB::White && skyRow.back() == CRGB::White);
        for (uint16_t pixel = 0; pixel < skySize; ++pixel) {
            const auto value = expectedSky[skyStarts[segment]+pixel];
            assert(skyProfile.brightnessMask(pixel) == value);
            assert(skyRow[pixel+1] == CRGB(value,value,value));
            spec.mapLeds(LIGHTBOX_SKY,segment,pixel,0,[&](uint16_t led) { actualSky[led] = skyRow[pixel+1].r; });
        }

    }
    assert(actual == expected && actualSky == expectedSky);
    for (const uint16_t index : std::array<uint16_t,2>{4,UINT16_MAX}) {
        const LightboxSkyProfile invalid(index);
        assert(invalid.size() == 0 && invalid.brightnessMask(0) == 0 && invalid.brightnessMask(UINT16_MAX) == 0);
    }
    const auto skyOwned = skyMask(), physicalCore = skyCoreMask();
    unsigned extensions = 0;
    for (uint16_t led=0; led<226; ++led) {
        if (physicalCore[led]) assert(skyOwned[led] && actualSky[led] == 11);
        else if (skyOwned[led]) { assert(actualSky[led] == 11); ++extensions; }
    }
    assert(extensions == 26);
    for (const auto led : {83,97,118,134,158,173,197,214}) assert(actualSky[led] == 11);
    assert(LightboxGroundProfile(4).brightnessMask(0) == 0);
    assert(actual[72] == 255); // Physical Frame3 alone has nominal centre120.
    for (const auto led : {107,108,145,146,185}) assert(actual[led] == 213);
    for (const auto led : {75,105,111,142,149,182,189,222}) assert(actual[led] == 43);
    for (const auto led : {82,98,117,135,157,174,196,215}) assert(actual[led] == 21);
    // Every visible arm rises/falls smoothly; adjacent rounded steps differ by
    // at most one unit within each straight ramp, including tie positions.
    for (const auto range : {std::pair{71,72}, {72,75},
                            {75,82}, {98,105}, {105,106}, {108,111}, {111,117}, {135,142},
                            {142,144}, {146,149}, {149,157}, {174,182}, {182,184},
                            {185,189}, {189,196}, {215,222}, {222,225}}) {
        const bool rising = actual[range.second] >= actual[range.first];
        int smallest = 256, largest = -1;
        for (int led = range.first+1; led <= range.second; ++led) {
            const int step = int(actual[led]) - actual[led-1];
            assert(rising ? step >= 0 : step <= 0);
            const int magnitude = rising ? step : -step;
            smallest = std::min(smallest, magnitude);
            largest = std::max(largest, magnitude);
        }
        assert(largest - smallest <= 1);
    }
    std::array<CRGB,38> guarded;
    guarded.fill(CRGB::White);
    for (auto *effect : {&ground, &sky}) {
        effect->fillSegmentArray(guarded.data()+1, 0, 0, 0, 0);
        effect->fillSegmentArray(guarded.data()+1, 10, 4, 0, 0);
        effect->fillSegmentArray(guarded.data()+1, 10, UINT16_MAX, 0, 0);
    }
    ground.fillSegmentArray(guarded.data()+1, 36, 0, 0, 0);
    ground.fillSegmentArray(guarded.data()+1, 22, 1, 0, 0);
    sky.fillSegmentArray(guarded.data()+1, 16, 0, 0, 0);
    assert(std::all_of(guarded.begin(), guarded.end(), [](const CRGB &pixel) { return pixel == CRGB::White; }));
    for (const auto layout : std::array<uint16_t,3>{LIGHTBOX_LEDS_IN_FRAME, LIGHTBOX_FRAMES_IN_BOX, 999}) {
        const auto [factories, mirrors] = lightboxOverlaySelector(layout);
        assert(factories.empty());
    }
}

static void compositionUsesOwnershipIncludingBlack() {
    LightboxSpec geometry;
    LightboxComposition composer(geometry);
    assert(composer.nbLeds() == 226);
    const auto groundOwned = groundMask(), skyOwned = skyMask();
    std::array<CRGB,226> ground, sky, output;
    ground.fill(CRGB::Red);
    sky.fill(CRGB::Blue);
    output.fill(CRGB::White);
    composer.compose(ground.data(), sky.data(), output.data());
    for (uint16_t led = 0; led < output.size(); ++led) {
        assert(output[led] == (skyOwned[led] ? CRGB::Blue : groundOwned[led] ? CRGB::Red : CRGB::Black));
    }
    sky.fill(CRGB::Black);
    output.fill(CRGB::White);
    composer.compose(ground.data(), sky.data(), output.data());
    for (uint16_t led = 0; led < output.size(); ++led) {
        assert(output[led] == (!skyOwned[led] && groundOwned[led] ? CRGB::Red : CRGB::Black));
    }
    for (uint16_t led = 0; led < 35; ++led) assert(output[led] == CRGB::Black);
    for (uint16_t led = 35; led <= 70; ++led) assert(output[led] == CRGB::Black);
}

struct SceneRecord {
    uint32_t at;
    uint16_t layout, frames;
    String palette;
    uint16_t maxSegmentSize;
    CRGBPalette16 paletteColours;
    String effect;
};
struct DrawRecord { uint32_t at; uint16_t layout; fract16 progress = 0; };
struct Tracking {
    std::vector<SceneRecord> scenes, fades;
    std::vector<DrawRecord> draws;
};

// Test-only decorators observe public factory/context boundaries and delegate
// drawing to Ground calibration/noise, Sky noise and FadeTransition code.
class TrackedCalibration : public GroundCalibrationEffect {
    Tracking &tracking;
public:
    TrackedCalibration(const RenderableContext &ctx, Tracking &tracking): GroundCalibrationEffect(ctx), tracking(tracking) {}
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis, context.layoutId});
        GroundCalibrationEffect::fillSegmentArray(pixels, size, segment, progress, elapsed);
    }
};

class TrackedDepthTide : public DepthTideEffect {
    Tracking &tracking;
public:
    TrackedDepthTide(const RenderableContext &ctx, Tracking &tracking): DepthTideEffect(ctx), tracking(tracking) {
        assert(ctx.parameters.empty());
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis,context.layoutId,progress});
        DepthTideEffect::fillSegmentArray(pixels,size,segment,progress,elapsed);
        assert(size > 0 && std::all_of(pixels,pixels+size,[&](const CRGB &pixel) { return pixel == pixels[0]; }));
    }
};

class TrackedSwirl : public SwirlEffect {
    Tracking &tracking;
public:
    TrackedSwirl(const RenderableContext &ctx, Tracking &tracking): SwirlEffect(ctx), tracking(tracking) {
        assert(ctx.parameters == calmSwirlParams());
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis,context.layoutId,progress});
        SwirlEffect::fillSegmentArray(pixels,size,segment,progress,elapsed);
    }
};

class TrackedGradient : public GradientEffect {
    Tracking &tracking;
public:
    TrackedGradient(const RenderableContext &ctx, Tracking &tracking): GradientEffect(ctx), tracking(tracking) {
        assert(ctx.parameters.size() == 2);
        assert(ctx.parameters.at(GradientEffect::PARAM_COLOUR_START) <= 255);
        assert(ctx.parameters.at(GradientEffect::PARAM_DENSITY_VARIATION) < 85);
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis,context.layoutId,progress});
        GradientEffect::fillSegmentArray(pixels, size, segment, progress, elapsed);
    }
};

class TrackedGroundNoise : public GroundNoise2DEffect {
    Tracking &tracking;
public:
    TrackedGroundNoise(const RenderableContext &ctx, Tracking &tracking): GroundNoise2DEffect(ctx), tracking(tracking) {
        assert(ctx.parameters == groundNoiseContext().parameters);
        assert(ctx.maxSegmentSize == 24);
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis,context.layoutId,progress});
        GroundNoise2DEffect::fillSegmentArray(pixels, size, segment, progress, elapsed);
    }
};

class TrackedNoise : public SkyNoise2DEffect {
    Tracking &tracking;
public:
    TrackedNoise(const RenderableContext &ctx, Tracking &tracking): SkyNoise2DEffect(ctx), tracking(tracking) {
        assert(ctx.parameters == skyNoiseContext().parameters);
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis, context.layoutId});
        SkyNoise2DEffect::fillSegmentArray(pixels, size, segment, progress, elapsed);
    }
};

class TrackedLinearNoise : public NoiseEffect {
    Tracking &tracking;
public:
    TrackedLinearNoise(const RenderableContext &ctx, Tracking &tracking): NoiseEffect(ctx), tracking(tracking) {
        assert(ctx.parameters.size()==2);
        const auto scale=ctx.parameters.at(NoiseEffect::PARAM_NOISE_SCALE);
        const auto speed=ctx.parameters.at(NoiseEffect::PARAM_SPEED_DIVIDER);
        assert(scale>=40 && scale<80 && speed>=10 && speed<30);
    }
    void fillSegmentArray(CRGB *pixels, uint16_t size, uint16_t segment, fract16 progress, unsigned long elapsed) override {
        if (segment == 0) tracking.draws.push_back({clockMillis,context.layoutId,progress});
        NoiseEffect::fillSegmentArray(pixels,size,segment,progress,elapsed);
        assert(size > 0 && std::all_of(pixels,pixels+size,[&](const CRGB &pixel) { return pixel == pixels[0]; }));
    }
};

class LinearNoiseFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    LinearNoiseFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis,ctx.layoutId,ctx.durationInFrames,ctx.palette.name,ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedLinearNoise>(ctx,tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class CalibrationFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    CalibrationFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis, ctx.layoutId, ctx.durationInFrames, ctx.palette.name, ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedCalibration>(ctx, tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class DepthTideFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    DepthTideFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis,ctx.layoutId,ctx.durationInFrames,ctx.palette.name,ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedDepthTide>(ctx,tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class SwirlFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    SwirlFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis,ctx.layoutId,ctx.durationInFrames,ctx.palette.name,ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedSwirl>(ctx,tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class GradientFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    GradientFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis, ctx.layoutId, ctx.durationInFrames, ctx.palette.name, ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedGradient>(ctx, tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class GroundNoiseFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    GroundNoiseFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis, ctx.layoutId, ctx.durationInFrames, ctx.palette.name, ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedGroundNoise>(ctx, tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class NoiseFactoryObserver : public BaseRenderableFactory<CRGB> {
    RenderableFactoryRef<CRGB> original;
    Tracking &tracking;
public:
    NoiseFactoryObserver(RenderableFactoryRef<CRGB> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<CRGB>> create(const RenderableContext &ctx) const override {
        tracking.scenes.push_back({clockMillis, ctx.layoutId, ctx.durationInFrames, ctx.palette.name, ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return std::make_unique<TrackedNoise>(ctx, tracking);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

class FadeFactoryObserver : public BaseRenderableFactory<uint8_t> {
    RenderableFactoryRef<uint8_t> original;
    Tracking &tracking;
public:
    FadeFactoryObserver(RenderableFactoryRef<uint8_t> original, Tracking &tracking)
        : BaseRenderableFactory(original->id), original(original), tracking(tracking) {}
    std::unique_ptr<Renderable<uint8_t>> create(const RenderableContext &ctx) const override {
        tracking.fades.push_back({clockMillis, ctx.layoutId, ctx.durationInFrames, ctx.palette.name, ctx.maxSegmentSize,ctx.palette.palette,original->name()});
        return original->create(ctx);
    }
    const char *name() const override { return original->name(); }
    Params params() const override { return original->params(); }
};

struct FactoryObservation {
    RenderableFactoryRef<CRGB> originalCalibration = GroundCalibrationEffect::factory;
    RenderableFactoryRef<CRGB> originalDepthTide = DepthTideEffect::factory;
    RenderableFactoryRef<CRGB> originalSwirl = SwirlEffect::factory;
    RenderableFactoryRef<CRGB> originalGradient = GradientEffect::factory;
    RenderableFactoryRef<CRGB> originalGroundNoise = GroundNoise2DEffect::factory;
    RenderableFactoryRef<CRGB> originalNoise = SkyNoise2DEffect::factory;
    RenderableFactoryRef<CRGB> originalLinearNoise = NoiseEffect::factory;
    RenderableFactoryRef<uint8_t> originalFade = FadeTransition::factory;
    Tracking tracking;
    CalibrationFactoryObserver calibration{originalCalibration, tracking};
    DepthTideFactoryObserver depthTide{originalDepthTide, tracking};
    SwirlFactoryObserver swirl{originalSwirl, tracking};
    GradientFactoryObserver gradient{originalGradient, tracking};
    GroundNoiseFactoryObserver groundNoise{originalGroundNoise, tracking};
    NoiseFactoryObserver noise{originalNoise, tracking};
    LinearNoiseFactoryObserver linearNoise{originalLinearNoise, tracking};
    FadeFactoryObserver fade{originalFade, tracking};
    FactoryObservation() { GroundCalibrationEffect::factory = &calibration; DepthTideEffect::factory = &depthTide; SwirlEffect::factory = &swirl; GradientEffect::factory = &gradient; GroundNoise2DEffect::factory = &groundNoise; SkyNoise2DEffect::factory = &noise; NoiseEffect::factory = &linearNoise; FadeTransition::factory = &fade; }
    ~FactoryObservation() { GroundCalibrationEffect::factory = originalCalibration; DepthTideEffect::factory = originalDepthTide; SwirlEffect::factory = originalSwirl; GradientEffect::factory = originalGradient; GroundNoise2DEffect::factory = originalGroundNoise; SkyNoise2DEffect::factory = originalNoise; NoiseEffect::factory = originalLinearNoise; FadeTransition::factory = originalFade; }
};

static std::vector<SceneRecord> scenesFor(const Tracking &tracking, uint16_t layout) {
    std::vector<SceneRecord> result;
    for (const auto &scene : tracking.scenes) if (scene.layout == layout) result.push_back(scene);
    return result;
}

static void assertSameScenePalette(const SceneRecord &left, const SceneRecord &right) {
    assert(left.palette == right.palette);
    for (uint8_t entry = 0; entry < 16; ++entry) {
        assert(left.paletteColours[entry] == right.paletteColours[entry]);
    }
}

static void assertPairedScenePalettes(const Tracking &tracking) {
    const auto ground = scenesFor(tracking,LIGHTBOX_GROUND);
    const auto sky = scenesFor(tracking,LIGHTBOX_SKY);
    assert(ground.size() == sky.size());
    for (size_t scene = 0; scene < ground.size(); ++scene) {
        assert(ground[scene].at == sky[scene].at);
        assertSameScenePalette(ground[scene],sky[scene]);
        if (ground[scene].palette=="Rainbow") assert(ground[scene].effect!="DepthTideEffect");
    }
}

static void controllerPicksOnePaletteForBothScenes() {
    FactoryObservation observed;
    LightboxController controller(false,false);
    LightboxLayer referenceGround(LightboxRegion::GROUND), referenceSky(LightboxRegion::SKY);
    // One weighted selection may reject tail values; replay all its raw draws.
    const auto rejectionSeed=seedForPaletteRejection();
    uint16_t firstSceneSeed=1234;
    if (!LIGHTBOX_GROUND_CALIBRATION) {
        // Force Rainbow plus an unfiltered Tide choice, exposing any layer bypass.
        bool found=false;
        for (unsigned seed=0; seed<65536; ++seed) {
            random16_set_seed(uint16_t(seed));
            if (referenceGround.spec().randomPalette().name!="Rainbow") continue;
            const auto [layout,effect,mirror]=referenceGround.spec().config.randomEffect();
            if (effect==DepthTideEffect::factory) { firstSceneSeed=uint16_t(seed); found=true; break; }
        }
        assert(found);
    }
    random16_set_seed(firstSceneSeed);
    const uint32_t start = UINT32_MAX-uint32_t{9999};
    for (const uint32_t elapsed : {0u,33u,19967u,20000u,80007u,100007u}) {
        clockMillis = start+elapsed;
        if (elapsed == 20000) random16_set_seed(rejectionSeed);
        const bool due = referenceGround.sceneDue(clockMillis) || referenceSky.sceneDue(clockMillis);
        const auto initialSeed = random16_get_seed();
        const auto referenceStart = observed.tracking.scenes.size();
        if (due) {
            // Replay exactly one palette selection and the real two scene factories.
            const auto &palette = referenceGround.spec().randomPalette();
            if (elapsed == 0) assert(palette.name == "Rainbow");
            referenceGround.changeScene(clockMillis,palette);
            referenceSky.changeScene(clockMillis,palette);
        }
        referenceGround.render(clockMillis);
        referenceSky.render(clockMillis);
        assert(!referenceGround.sceneDue(clockMillis) && !referenceSky.sceneDue(clockMillis));
        const auto expectedSeed = random16_get_seed();
        const std::vector<SceneRecord> expectedScenes(
            observed.tracking.scenes.begin()+referenceStart,observed.tracking.scenes.end());
        assert(expectedScenes.size() == (due ? 2u : 0u));

        random16_set_seed(initialSeed);
        const auto actualStart = observed.tracking.scenes.size();
        assert(controller.update(clockMillis));
        assert(random16_get_seed() == expectedSeed);
        assert(observed.tracking.scenes.size()-actualStart == expectedScenes.size());
        for (size_t scene = 0; scene < expectedScenes.size(); ++scene) {
            const auto &actual = observed.tracking.scenes[actualStart+scene];
            assert(actual.at == expectedScenes[scene].at && actual.layout == expectedScenes[scene].layout);
            assertSameScenePalette(actual,expectedScenes[scene]);
            assert(actual.effect==expectedScenes[scene].effect);
        }
        if (due) {
            const auto &ground = observed.tracking.scenes[actualStart];
            const auto &sky = observed.tracking.scenes[actualStart+1];
            assert(ground.layout == LIGHTBOX_GROUND && sky.layout == LIGHTBOX_SKY);
            assertSameScenePalette(ground,sky);
            if (elapsed == 0) assert(ground.palette == "Rainbow");
            if (ground.palette=="Rainbow") assert(ground.effect!="DepthTideEffect");
        }
        // A rejected frame must not draw a palette or create either scene.
        const auto sceneCount = observed.tracking.scenes.size();
        const auto seed = random16_get_seed();
        assert(!controller.update(clockMillis+uint32_t{1}));
        assert(random16_get_seed() == seed && observed.tracking.scenes.size() == sceneCount);
    }
    // The long skipped interval creates one pair at80007, not a replay of missed scenes.
    assert(scenesFor(observed.tracking,LIGHTBOX_GROUND).size() == 8); // Four reference/actual pairs.
}

static void delayedSceneKeepsOutgoingProgress() {
    if (LIGHTBOX_GROUND_CALIBRATION) return;
    FactoryObservation observed;
    LightboxController controller(false,false);
    for (uint32_t frame = 0; frame < 300; ++frame) {
        clockMillis = frame*33;
        assert(controller.update(clockMillis));
    }
    fract16 previousProgress = 0;
    for (const auto &draw : observed.tracking.draws) {
        if (draw.layout == LIGHTBOX_GROUND) previousProgress = draw.progress;
    }
    assert(previousProgress > 30000 && previousProgress < 35000);
    const auto previousDraws = observed.tracking.draws.size();
    clockMillis = 20000; // Scene changes after the display missed half its frames.
    assert(controller.update(clockMillis));
    for (const auto layout : {LIGHTBOX_GROUND}) {
        std::vector<fract16> phases;
        for (size_t index = previousDraws; index < observed.tracking.draws.size(); ++index) {
            if (observed.tracking.draws[index].layout == layout) phases.push_back(observed.tracking.draws[index].progress);
        }
        assert(phases.size() == 2 && phases[1] == 0);
        assert(phases[0] > previousProgress && phases[0]-previousProgress < 250);
    }
    // Outgoing frame progress advances while the incoming scene starts at0.
    // Every selected Ground effect keeps normal outgoing renderer progress during fades.

}

static void layersOwnBuffersAndIndependentTimers() {
    FactoryObservation observed;
    LightboxLayer ground(LightboxRegion::GROUND), sky(LightboxRegion::SKY);
    assert(ground.pixels() != sky.pixels());
    assert(ground.spec().region == LightboxRegion::GROUND && sky.spec().region == LightboxRegion::SKY);
    assert(ground.sceneDue(1000) && sky.sceneDue(1000));
    clockMillis = 1000;
    ground.render(clockMillis);
    const std::vector<CRGB> groundSnapshot(ground.pixels(), ground.pixels()+226);
    clockMillis = 4000;
    sky.render(clockMillis);
    assert(std::equal(groundSnapshot.begin(), groundSnapshot.end(), ground.pixels()));
    const std::vector<CRGB> skySnapshot(sky.pixels(), sky.pixels()+226);
    assert(!ground.sceneDue(20999) && ground.sceneDue(21000));
    clockMillis = 20999; ground.render(clockMillis);
    assert(scenesFor(observed.tracking, LIGHTBOX_GROUND).size() == 1);
    clockMillis = 21000; ground.render(clockMillis);
    assert(scenesFor(observed.tracking, LIGHTBOX_GROUND).size() == 2);
    assert(scenesFor(observed.tracking, LIGHTBOX_SKY).size() == 1);
    assert(std::equal(skySnapshot.begin(), skySnapshot.end(), sky.pixels()));
    assert(!sky.sceneDue(23999) && sky.sceneDue(24000));
    clockMillis = 23999; sky.render(clockMillis);
    assert(scenesFor(observed.tracking, LIGHTBOX_SKY).size() == 1);
    clockMillis = 24000; sky.render(clockMillis);
    const auto groundScenes = scenesFor(observed.tracking, LIGHTBOX_GROUND);
    const auto skyScenes = scenesFor(observed.tracking, LIGHTBOX_SKY);
    assert(groundScenes.size() == 2 && skyScenes.size() == 2);
    assert(groundScenes[0].at == 1000 && groundScenes[1].at == 21000);
    assert(skyScenes[0].at == 4000 && skyScenes[1].at == 24000);
    for (const auto &scene : observed.tracking.scenes) {
        assert(scene.frames == 600);
        assert(scene.maxSegmentSize == (scene.layout == LIGHTBOX_GROUND ? 24 : 18));
    }
    for (const auto &fade : observed.tracking.fades) assert(fade.frames == 90 && fade.maxSegmentSize == 41);
}

static void controllerRendersBothLayersOnOneFrame() {
    FactoryObservation observed;
    random16_set_seed(8321);
    LightboxStarsState referenceStars;
    random16_set_seed(8321);
    LightboxController controller(false, true);
    const auto groundOwned = groundMask(), skyOwned = skyMask(), skyVisible = skyVisibleMask();
    const auto groundRed = groundRedMask();
    const auto groundBrightness = groundBrightnessOracle();
    assert(controller.nbLeds() == 226 && controller.brightness() == 120);
    auto *output = controller.leds();
    assert(output && observed.tracking.scenes.empty());
    clockMillis = 73;
    assert(controller.update(clockMillis));
    assert(observed.tracking.scenes.size() == 2 && observed.tracking.draws.size() == 2);
    std::array<CRGB,35> expectedStars;
    renderLightboxStars(referenceStars, 0, expectedStars.data(), expectedStars.size(), 35);
    expectedStartupFade(expectedStars.data(), expectedStars.size(), 0);
    assert(std::equal(expectedStars.begin(), expectedStars.end(), output));
    assert(std::all_of(output, output+226, [](const CRGB &pixel) { return pixel == CRGB::Black; }));
    const std::vector<CRGB> firstFrame(output, output+226);
    clockMillis = 105;
    assert(!controller.update(clockMillis));
    assert(observed.tracking.draws.size() == 2);
    assert(std::equal(firstFrame.begin(), firstFrame.end(), output));
    clockMillis = 106;
    assert(controller.update(clockMillis));
    assert(observed.tracking.draws.size() == 4);
    assert(observed.tracking.draws[2].at == 106 && observed.tracking.draws[3].at == 106);
    assert(observed.tracking.draws[2].layout != observed.tracking.draws[3].layout);

    // Actual weighted Ground effects and Sky2D Noise/Swirl stay present through paired
    // 20-second scenes and their 90-frame fades; output uses one shared buffer.
    bool starsChanged = false, groundColored = false, skyColored = false;
    for (uint32_t frame = 2; frame < 1500; ++frame) {
        // Poison excluded physical frames; composition and Stars must replace them.
        std::fill_n(output,71,CRGB::Green);
        clockMillis = 73 + frame*33;
        assert(controller.update(clockMillis) && controller.leds() == output);
        // A persistent reference state shares only the initial seed, never a
        // Ground/Sky scene clock. Exact equality spans all scene/fade boundaries.
        renderLightboxStars(referenceStars, clockMillis-73, expectedStars.data(), expectedStars.size(), 35);
        expectedStartupFade(expectedStars.data(), expectedStars.size(), frame*33);
        assert(std::equal(expectedStars.begin(), expectedStars.end(), output));
        if (frame*33 >= 5000) assert(starsDarkPixels(output).empty() == ((frame*33)%400 < 200));
        unsigned ownedCount = 0, reds = 0, blues = 0;
        for (uint16_t led = 0; led < 226; ++led) {
            const bool owned = groundOwned[led] || skyOwned[led];
            const bool visible = groundOwned[led] || skyVisible[led];
            if (visible && frame*33 >= 5000) assert(output[led] != CRGB::Black);
            if (led < 35) {
                starsChanged |= output[led] != firstFrame[led];
            } else if (!owned) assert(output[led] == CRGB::Black);
            groundColored |= groundOwned[led] && output[led] != CRGB::Black;
            skyColored |= skyOwned[led] && output[led] != CRGB::Black;
            if (owned) ++ownedCount;
            if (LIGHTBOX_GROUND_CALIBRATION && groundOwned[led] && !skyOwned[led]) {
                const auto mask = frame*33 >= 5000 ? groundBrightness[led]
                    : (uint32_t(groundBrightness[led])*frame*33+2500)/5000;
                assert(output[led] == (groundRed[led] ? CRGB(mask,0,0) : CRGB(0,0,mask)));
                reds += output[led].r != 0;
                blues += output[led].b != 0;
            }
        }
        assert(ownedCount == 155);
        if (LIGHTBOX_GROUND_CALIBRATION && frame*33 >= 5000) assert(reds == 32 && blues == 57);
        for (uint16_t led = 35; led <= 70; ++led) assert(output[led] == CRGB::Black);
        const auto drawCount = observed.tracking.draws.size();
        const auto sceneCount = observed.tracking.scenes.size();
        ++clockMillis;
        assert(!controller.update(clockMillis));
        assert(observed.tracking.draws.size() == drawCount && observed.tracking.scenes.size() == sceneCount);
        assert(std::equal(expectedStars.begin(), expectedStars.end(), output));
    }
    assert(starsChanged && groundColored && skyColored);
    for (const auto layout : {LIGHTBOX_GROUND, LIGHTBOX_SKY}) {
        const auto scenes = scenesFor(observed.tracking, layout);
        assert(scenes.size() == 3 && scenes.front().at == 73);
        for (size_t index = 0; index < scenes.size(); ++index) {
            assert(scenes[index].frames == 600);
            assert(scenes[index].maxSegmentSize == (layout == LIGHTBOX_GROUND ? 24 : 18));
            (void)sharedPaletteIndex(scenes[index].palette);
            if (index > 0) {
                const auto elapsed = uint32_t(scenes[index].at - scenes[index-1].at);
                assert(elapsed >= 20000 && elapsed <= 20033);
            }
        }
    }
    assertPairedScenePalettes(observed.tracking);
    assert(observed.tracking.fades.size() == observed.tracking.scenes.size());
    for (const auto &fade : observed.tracking.fades) {
        assert(fade.frames == 90);
        assert(fade.layout == LIGHTBOX_LEDS_IN_FRAME && fade.maxSegmentSize == 41);
    }
}

static void controllerFrameGateHandlesClockWrap() {
    FactoryObservation observed;
    LightboxController controller(false, true);
    const uint32_t start = UINT32_MAX-16;
    clockMillis = start; assert(controller.update(clockMillis));
    clockMillis = start+uint32_t{32}; assert(!controller.update(clockMillis));
    clockMillis = start+uint32_t{33}; assert(controller.update(clockMillis));
    assert(observed.tracking.scenes.size() == 2 && observed.tracking.draws.size() == 4);
}

static void controllerCanRunStarsOnly() {
    static_assert(!LIGHTBOX_STARS_ONLY && !LIGHTBOX_STARS_ENABLED && LIGHTBOX_STARS_SPARKLE_ENABLED);
    FactoryObservation observed;
    random16_set_seed(99);
    LightboxStarsState reference;
    random16_set_seed(99);
    LightboxController controller(true);
    auto *output = controller.leds();
    assert(controller.nbLeds() == 226 && controller.brightness() == 120);
    std::array<CRGB,35> expected;
    bool changed = false, colored = false;
    std::array<CRGB,35> first, fullBrightness;
    std::array<bool,35> animated{};
    for (uint32_t frame = 0; frame < 1200; ++frame) {
        // Poison excluded frames to prove every due Stars-only pass clears them.
        std::fill_n(output+35, 191, CRGB::Green);
        clockMillis = 1000+frame*33;
        assert(controller.update(clockMillis));
        renderLightboxStars(reference, frame*33, expected.data(), expected.size(), 35);
        expectedStartupFade(expected.data(), expected.size(), frame*33);
        assert(std::equal(expected.begin(), expected.end(), output));
        if (frame*33 >= 5000) assert(starsDarkPixels(output).empty() == ((frame*33)%400 < 200));
        for (uint16_t led = 35; led < 226; ++led) assert(output[led] == CRGB::Black);
        assert(observed.tracking.scenes.empty() && observed.tracking.fades.empty() && observed.tracking.draws.empty());
        if (frame == 152) fullBrightness = expected;
        if (frame > 152) for (uint16_t pixel = 0; pixel < 35; ++pixel) {
            animated[pixel] |= expected[pixel] != fullBrightness[pixel];
            colored |= expected[pixel].r != expected[pixel].g || expected[pixel].g != expected[pixel].b;
        }
        if (frame == 0) first = expected;
        else changed |= expected != first;
        const std::vector<CRGB> snapshot(output, output+226);
        ++clockMillis;
        assert(!controller.update(clockMillis));
        assert(std::equal(snapshot.begin(), snapshot.end(), output));
    }
    assert(changed && colored && std::all_of(animated.begin(),animated.end(),[](bool value) { return value; }));
}

static void defaultControllerRendersGroundSkyWithoutStars() {
    static_assert(!LIGHTBOX_STARS_ONLY && !LIGHTBOX_STARS_ENABLED && LIGHTBOX_STARS_SPARKLE_ENABLED);
    FactoryObservation observed;
    LightboxController controller;
    const auto groundOwned = groundMask(), skyOwned = skyMask(), skyVisible = skyVisibleMask();
    auto *output = controller.leds();
    bool groundColored = false, skyColored = false;
    std::array<CRGB,226> baseline;
    std::array<bool,226> animated{};
    for (uint32_t frame = 0; frame < 1500; ++frame) {
        std::fill_n(output,71,CRGB::Green);
        clockMillis = 2000+frame*33;
        assert(controller.update(clockMillis));
        if (frame == 0) assert(std::all_of(output, output+226, [](const CRGB &pixel) { return pixel == CRGB::Black; }));
        if (frame*33 >= 5000) assert(std::count_if(output,output+226,[](const CRGB &pixel) { return pixel == CRGB::Black; }) == 71);
        if (frame == 152) std::copy_n(output,226,baseline.begin());
        for (uint16_t led = 0; led < 226; ++led) {
            if (frame > 152 && (groundOwned[led] || skyVisible[led])) animated[led] |= output[led] != baseline[led];
            if (led < 71 || (!groundOwned[led] && !skyVisible[led])) assert(output[led] == CRGB::Black);
            else if (frame*33 >= 5000) assert(output[led] != CRGB::Black);
            groundColored |= groundOwned[led] && output[led] != CRGB::Black;
            skyColored |= skyOwned[led] && output[led] != CRGB::Black;
        }
    }
    assert(groundColored && skyColored);
    unsigned animatedCount = 0;
    for (uint16_t led = 0; led < 226; ++led) {
        if (groundOwned[led] || skyVisible[led]) { assert(animated[led]); ++animatedCount; }
    }
    assert(animatedCount == 155);
    for (const auto layout : {LIGHTBOX_GROUND, LIGHTBOX_SKY}) {
        const auto scenes = scenesFor(observed.tracking, layout);
        assert(scenes.size() == 3);
        for (const auto &scene : scenes) {
            assert(scene.frames == 600);
            (void)sharedPaletteIndex(scene.palette);
        }
    }
    assertPairedScenePalettes(observed.tracking);
    assert(observed.tracking.fades.size() == 6);
    for (const auto &fade : observed.tracking.fades) assert(fade.frames == 90);
}

static void startupFadeUsesClockZeroAndPermanentlyCompletes() {
    static_assert(LIGHTBOX_START_DELAY_MILLIS == 1000 && LIGHTBOX_STARTUP_FADE_MILLIS == 5000);
    for (const uint32_t start : {uint32_t{0}, UINT32_MAX-uint32_t{2499}}) {
        random16_set_seed(5678); LightboxStarsState reference;
        random16_set_seed(5678); LightboxController controller(true);
        const auto check = [&](uint32_t elapsed, bool fading) {
            clockMillis = start+elapsed;
            assert(controller.update(clockMillis));
            std::array<CRGB,35> raw;
            renderLightboxStars(reference, elapsed, raw.data(), raw.size(), 35);
            auto expected = raw;
            if (fading) expectedStartupFade(expected.data(), expected.size(), elapsed);
            assert(std::equal(expected.begin(), expected.end(), controller.leds()));
            for (uint16_t led = 35; led < 226; ++led) assert(controller.leds()[led] == CRGB::Black);
            return std::pair{raw,expected};
        };
        const auto initial = check(0, true);
        assert(std::all_of(initial.second.begin(), initial.second.end(), [](const CRGB &pixel) { return pixel == CRGB::Black; }));
        const auto midpoint = check(2500, true); // Also exercises now==0 on a wrapped start.
        assert(midpoint.first != midpoint.second);
        assert(std::any_of(midpoint.second.begin(), midpoint.second.end(), [](const CRGB &pixel) { return pixel != CRGB::Black; }));
        const auto full = check(5000, false);
        assert(full.first == full.second);
        // A later full millis() rollover cannot restart the completed startup fade.
        check(UINT32_MAX-16, false);
        check(16, false);
    }
}

int main() {
    fixedRolesAndPalettes();
    depthTideLandmarksAndGuards();
    retainedSwirlLandmarks();
    retainedGradientLandmarks();
    remainingFrameGeometry();
    starsBrightnessHasGentlePeriodicBounds();
    starsClustersAtExactBoundaries();
    skyNoiseSamplesTwoDimensionsAndOneTime();
    groundNoiseCropsOneFullWidthField();
    groundCalibrationMarksExactPhysicalCorners();
    brightnessOverlayFollowsPhysicalAnchors();
    compositionUsesOwnershipIncludingBlack();
    layersOwnBuffersAndIndependentTimers();
    controllerPicksOnePaletteForBothScenes();
    delayedSceneKeepsOutgoingProgress();
    controllerRendersBothLayersOnOneFrame();
    controllerFrameGateHandlesClockWrap();
    controllerCanRunStarsOnly();
    defaultControllerRendersGroundSkyWithoutStars();
    startupFadeUsesClockZeroAndPermanentlyCompletes();
    std::cout << "PASS: visible66-pixel Sky rows with uniform11 masks and155 animated Ground/Sky pixels; DepthTide physical-depth landmarks, uniform effect rows, retained outgoing progress and twelve palette fixtures; fixed Ground/Sky roles; Frosted Night RGB Stars noise with independent offset sparkles, stable separated2–4LED clusters,90–100 breathing over4s and global-RNG independence; "
                 "inclusive red corner markers/blue sides with Frame3 centre120 and other centres100 brightness compensation; retained 2D noise and centre-crop checks; "
                 "independent buffers and20-second scene timers;1500 optional Ground/Sky/Stars frames and90-frame fades; "
                 "1200 explicit Stars-only frames without Ground/Sky scenes; shared11 weighted palettes with15% Rainbow, one shared palette per paired scene and no Tide on Rainbow; Ground 2D/Gradient/Tide/Swirl 15/15/35/35 and Sky 2D/Swirl, Stars off; one-time five-second startup fade; excluded pixels black; frame gate including clock wrap.\n";
}
