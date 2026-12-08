# Lightbox layer and composition checks

These native tests compile the actual LightboxSpec, LightboxLayer,
LightboxComposition and LightboxController with the paired LED-Segments library.
They do not access a board, register a FastLED controller, or transmit LED data.
Only Arduino string/min/max adapters and a controlled clock are provided.
For non-Rainbow palettes, Ground uses 2D Noise15%, Gradient15%, DepthTide35%
and Swirl35%. Rainbow removes DepthTide and retains relative weights15/15/35
for 2D Noise, Gradient and Swirl (about23.08%/23.08%/53.85%).
Existing observers validate each factory’s correct context. Sky chooses equally
between 2D Noise and Swirl.
Sky2D Noise uses factory-default scales64/64 and speed divider40;
Sky Swirl uses reversal0/speed divider50 from the spec.

```sh
FASTLED_SRC=/path/to/FastLED/src python3 tests/lightbox/run.py --sanitize
```

The paired library defaults to `../LED-Segments/src`; override it with
`--library-src /path/to/LED-Segments/src`. Dependencies are never downloaded and
all build files are temporary. `CXX` selects the compiler (default `clang++`).

Checks cover the four actual Ground factories at weights 15/15/35/35 and
Sky 2D Noise/Swirl at 1/1, effect-specific overrides, contexts and ownership.
The shared pool contains11 choices: three Vibrant, six Traditional, Mulled Wine
and the library Rainbow. Each controller scene makes one selection and passes
the same palette to Ground and Sky; their effects remain separate selections. Each normal choice has
weight17 and Rainbow has weight30, for total200. Over65400 accepted draws per
region, each normal palette appears5559 times and Rainbow9810 times (15%). The
136-value incomplete tail is rejected. An
interleaved spec-level reference stream verifies contiguous buckets, rejection
of tail values and exact RNG advancement for independent standalone calls. Rainbow is compared by name and
all16 FastLED Rainbow_gp bytes, without cross-TU pointer comparisons.
Independent48-byte fixtures still validate the 12-entry Studio
catalog/576 retained RGB bytes; the approved Traditional preview entries remain intact.
Removed Muted, Birch, Nordic Linen and Rosewood presets remain absent. Real Sky effect selection is
balanced32768/32768 over65536 seeded calls. Ground uses two complementary
seeded runs of 32768 calls, covering both RNG parity streams. Combined counts
are 9831/9830/22938/22937: the deterministic CDF rounding of 15/15/35/35 percent.
Filtered Rainbow metadata and65536 actual selections prove Tide is excluded
while every remaining Ground effect is available; normal-palette sampling still
selects Tide. Sky retains1/1 for both palette paths. All actual selections stay
in their Ground/Sky region layouts. Short integrations accept any allowed
palette/effect without requiring all choices to appear.

Direct DepthTide landmarks verify uniform rows, shared Ground/Sky physical
phase, ordered back-to-front crests, cyclic closure and positive palette colors.
Null, empty, oversized and invalid-layout/row inputs leave guards untouched.
Only two depth metadata fields are added to the renderable. A delayed-scene
fixture verifies outgoing renderer progress advances by one frame while the
incoming scene starts at phase0. Actual weighted Ground effects and Sky 2D Noise/Swirl choices
are delegated during integration. Direct profile tests require a uniform mask11 across all Sky cores and extensions, independently of colours.

Independent standalone layer buffers and staggered scene starts retain their
20-second fallback timers and90-frame/three-second fades. Controller scenes
start both layers together and compare their names and all48 palette bytes.
A seeded replay uses one weighted palette selection plus the real explicit scene APIs, then
checks the controller's resulting RNG state. It covers shared Rainbow, palette rejection, first
and later scenes, a long missed interval, frame gating and uint32 clock wrap;
missed scenes are not replayed. Observed effect names prove paired Rainbow
Ground scenes exclude Tide. The initial seed would select Tide through the
unfiltered config, catching a layer that bypasses palette-aware selection. The default1500-frame run has Stars disabled, keeps physical frames1/2 black,
and requires all155 visible Ground/Sky LEDs to animate. All66 mapped Sky
pixels are visible:40 core pixels and26 extension pixels all use mask11,
with no brightness taper. The first71 excluded pixels are poisoned before
due frames and must be cleared; exactly those71 remain black after startup. All active palette phases remain above black after startup; excluded pixels
must be black, and both regions must show color activity. The exact synthetic composition test preserves black ownership.
An explicit combined Stars1500-frame run spans three scenes without wall-clock waiting. Its49.5s synthetic timeline
finishes both later3s fades after the20s and40s boundaries. An explicit `LightboxController(true)` Stars-only1200-frame run
creates no Ground/Sky scenes,
keeps all191 other LEDs black and requires all35 RGB pixels to animate with
three separated2–4 LED clusters during each200ms blackout and none during
each200ms gap. Every cluster size is observed across retained seeded cycles.
Frame gating remains 33ms, with unsigned clock-wrap checks.

Startup checks require the 1000ms hardware-delay constant and a 5000ms fade of
freshly composed output. The first controller frame is black, channels at2500ms
match rounded half intensity, and elapsed5000ms is full output. Starts at clock 0
and near uint32 rollover are covered. Completion stays latched after a later
full rollover; the existing scene-boundary references also prevent fade restarts.
Raw effect and sparkle-mask tests do not include this controller-only envelope.

Test-only factory decorators observe scene contexts and draw calls while
delegating selected drawing to actual GroundNoise2DEffect, GradientEffect,
DepthTideEffect, SwirlEffect, SkyNoise2DEffect and
FadeTransition.
Direct DepthTide and2D Noise regressions remain intact.
Calibration and previous effect observers remain available. No renderer,
composition, mapping, or scheduling implementation is copied into the tests.

Retained valid-size Swirl checks cover its earlier timing landmarks. Direct
Gradient checks cover phase landmarks, palette wrapping and its
zero-size guard. Focused 2D noise checks exercise column and physical-depth variation, one shared
time per frame, temporal change, the disabled physical-frame gap, parameter
defaults (spatial scales64/64 and speed divider40 ms) and zero clamps,
invalid/empty rows, and large coordinate wrapping.
The retained direct GroundNoise2DEffect tests require shorter rows to equal
exact centre slices of its 35-pixel field,
including a half-pixel centre offset for its 24-pixel row. Context observations
require actual layout-specific widths: Ground 24 and Sky 18; both transitions
use 41. Generic 35-wide crop regressions remain.

Calibration checks use independent physical ranges for inclusive red corner
markers and blue sides: 32 red/57 blue Ground LEDs before and after composition.
Ground and Sky now exclude the first physical frame. Marker
positions remain fixed through scene changes/fades and ignore palette/time.
Brightness checks use independent physical values for all 89 Ground pixels,
including Frame3 centre peak255, other centre peaks213, corners43, edges21,
and linear monotonic ramps. Only physical Frame3 has nominal centre120; the
other frames keep100, with corners20 and ends10. The shared ceiling is120. The multiplying overlay preserves red/blue hue. Independent masks for
all66 Sky pixels require uniform mask11 with Sky and its extensions enabled.
Nominal brightness is5 across cores and extensions, with no taper; geometry
is unchanged. Expanded sizes 15/17/16/18 and physical
positions are checked independently, including invalid indices and guard pixels.
All66 mapped Sky pixels retain their original noise coordinates;
the geometry still meets Ground without overlaps or unmapped gaps. The full
controller run verifies those exact Ground shades throughout fades. Metadata
records Ground maximum120 and Sky5, with nominal direct Stars100/output120. Unmapped LEDs and physical
frame2 stay black. Stars writes only the first35 pixels, with a90–100 nominal
brightness envelope applied after palette sampling and before masking. Its
independent base oracle rescales that nominal range to masks191–213 at the
shared120 ceiling.
Bounds, base restoration, stable cyclic clusters with lit gaps, and black
overwrite are checked;
an identically seeded persistent reference state proves exact continuity across
multiple Ground/Sky scene changes and fades. Ground owns89 pixels and Sky66, covering every physical LED71–225 exactly
once; all155 Ground/Sky pixels are visible. Ownership permits black colours.
Exact phase boundaries, long skipped intervals and uint32 timer wrap are covered.
Clusters can cross the physical wrap, allowing all35 LEDs to participate. Empty
outputs are untouched, and a single-LED output stays unmasked because no cluster fits.
The existing bounds fixture resizes during an off phase and checks independently
specified cluster counts and masked-length limits for each small output.
An independent seeded NoiseField checks every unmasked base colour against
the real palette/noise primitives and the intended brightness scaling. Separate
brightness landmarks, bounds, period and one-byte smoothness checks cover the
entire4000ms envelope and observe every level from90 through100. The RGB base matches the shared Frosted Night catalog palette exactly, stays
above black and continues evolving within off phases while black indices stay
fixed. Both default and explicitly enabled paths retain the three-cluster mask.
Seeded controls with sparkle offsets32768 and0 must produce different mask
sequences while preserving the exact same gap and unmasked RGB base. A third
identically seeded stream remains byte-identical despite unrelated global RNG
draws. Skipped intervals select only the current phase rather than replaying
missed blackouts; position choices may differ with absolute time. The black mask is applied after the base, so only sparkle pixels reach zero.
The explicit Stars-only mode runs1200 frames, creates no Ground/Sky scenes
or draws, and clears every pixel outside the first35 even when deliberately
poisoned before a due frame. Skipped updates leave all pixels unchanged.

`--sanitize` enables AddressSanitizer and UBSan. Known negative-left-shift code in
FastLED's gradient filler is excluded from shift-base instrumentation for that
third-party file only. LeakSanitizer is disabled on macOS, where unsupported.
