# LED-Segments-Specs
Display specs for LED Segments

## Lightbox

The Lightbox currently requires the companion `LED-Segments` changes on
`codex/lightbox` for palette selection and renderer transition hooks. Check out
that branch beside this project as `../LED-Segments` until the companion PR is
merged. The build also needs Node.js to generate the shared Palette Studio data.

`src/lightbox/LightboxSpec.h` defines six LED loops connected in series from the back of the box to the front. The data pin is `D7`
on the Seeeduino XIAO (SAMD21). The colour order is assumed to be `GRB`, as in
the other strip specs. The shared output brightness ceiling is `120` on the `0–255`
scale; Ground and Sky overlays and direct Stars scaling set effective levels.

Startup waits 1 second, then fades the freshly rendered animation from black to
its configured brightness over 5 seconds. This fade runs once after startup and
does not restart when scenes change. The timings are set in
`src/lightbox/config/LightboxStartupConfig.h`.

`LIGHTBOX_STARS_ONLY` and `LIGHTBOX_STARS_ENABLED` are currently false in
`src/lightbox/config/LightboxStarsConfig.h`. `LIGHTBOX_SKY_ENABLED` is true in
`src/lightbox/config/LightboxBrightnessConfig.h`. Ground and Sky are visible on
frames 3–6: 89 Ground LEDs and all 66 Sky LEDs can light, including the 26
restored extensions. All 155 LEDs on these frames can light; the 71 LEDs on both
back frames remain black.
Ground uses a weighted mix of four effects; Sky independently chooses 2D noise or Swirl equally. Stars settings below are
retained for an explicitly enabled preview.

Frame indices run from `0` (backmost) to `5` (frontmost). Pixel `0` in each frame
is at bottom centre; pixel indices follow clockwise strip order, with the
left Ground arm at the start and the right arm at the end. The six measured frame sizes total 226 LEDs. Physical
indices below are zero-based; group numbers and LED ranges match the one-based
wiring measurements:

| Group | Frame index | Frame | LED range (one-based, inclusive) | Physical indices (zero-based, inclusive) | Count |
| --- | --- | --- | --- | --- | --- |
| 1 | 0 | Backmost | 1–35 | 0–34 | 35 |
| 2 | 1 | Second from back | 36–71 | 35–70 | 36 |
| 3 | 2 | Third from back | 72–107 | 71–106 | 36 |
| 4 | 3 | Fourth from back | 108–145 | 107–144 | 38 |
| 5 | 4 | Fifth from back | 146–185 | 145–184 | 40 |
| 6 | 5 | Frontmost | 186–226 | 185–225 | 41 |
| **Total** | | | **1–226** | **0–225** | **226** |

Measured counts are stored in `LIGHTBOX_FRAME_LED_COUNTS` in
`src/lightbox/config/LightboxLayoutConfig.h`.
Each entry is independent; the total LED count, frame offsets, and
maximum segment size are derived from these values. The wiring assumes no
additional LEDs between frame loops.

Four layouts describe the same physical strip:

| Layout | Logical segments | Logical pixels | Selection |
| --- | --- | --- | --- |
| `LIGHTBOX_GROUND` | Four active frames (3–6) | Selected ground LEDs, start group then end group in increasing strip order | Ground layer effects and overlays |
| `LIGHTBOX_SKY` | Four active frames (3–6) | One contiguous 15–18 LED row per frame, in increasing strip order, including its ten core LEDs and side extensions | Sky layer effects and overlays |
| `LIGHTBOX_FRAMES_IN_BOX` | One box | Six frames, back to front; each pixel colours a whole frame | Available for explicit use |
| `LIGHTBOX_LEDS_IN_FRAME` | Six frames | Individual LEDs within each frame | Ground and Sky transitions; excluded from effects and overlays |

Ground selections are stored in `LIGHTBOX_GROUND_FRAMES`, alongside the physical
frame counts in `src/lightbox/config/LightboxLayoutConfig.h`:

| Group | Mode | Start count | End count | Logical pixels |
| --- | --- | --- | --- | --- |
| 1 | Commented out; reserved for Stars | — | — | 0 |
| 2 | Commented out | — | — | 0 |
| 3 | Ends | 12 | 9 | 21 |
| 4 | Ends | 11 | 10 | 21 |
| 5 | Ends | 13 | 11 | 24 |
| 6 | Ends | 12 | 11 | 23 |
| **Total** | | | | **89** |

For an Ends selection, logical pixels traverse the first `startCount` LEDs, then
the last `endCount` LEDs, without reversing either group. For example, frame 3
maps its logical pixels to physical indices `71–82`, then `98–106`. The two
counts can differ; overlapping selections are rejected. Frame 1 is commented
out of both Ground and Sky lists and reserved for the optional Stars output.
Stars is disabled, so frame 1 stays black. Frame 2 is also commented
out of both lists and stays off.
Each active entry stores its zero-based physical `frameIndex`. Logical segments
0–3 therefore map to physical frame indices 2, 3, 4, and 5. Commenting out an entry
updates the logical segment count automatically while physical frame counts and
strip offsets retain all six frames.

Sky's configured `LIGHTBOX_SKY_FRAMES` starts and shared `LIGHTBOX_SKY_LENGTH`
of 10 define the core on each active frame. `LightboxSkyProfile` retains
a row extending to the adjoining Ground boundaries, covering each frame's
remaining LEDs without overlap. `LIGHTBOX_SKY_ENABLED` is true in
`src/lightbox/config/LightboxBrightnessConfig.h`, enabling uniform Sky brightness 5.
`LIGHTBOX_SKY_EXTENSIONS_VISIBLE` is true in
`src/lightbox/config/LightboxLayoutConfig.h`, showing the 26 side extensions
at the same brightness as the cores. Set that flag to false to show only the ten core
LEDs per frame without changing the noise coordinates. Setting
`LIGHTBOX_SKY_ENABLED` false masks all Sky LEDs without removing their geometry.
The expanded row sizes, physical mapping and 2D-noise coordinates stay unchanged.
Frames 1 and 2 remain commented out.

| Group | Core start within frame (zero-based) | Core physical indices | Expanded physical indices | Logical pixels |
| --- | --- | --- | --- | --- |
| 1 | 13 (commented out; reserved for Stars) | — | — | 0 |
| 2 | 14 (commented out) | — | — | 0 |
| 3 | 15 | 86–95 | 83–97 | 15 |
| 4 | 15 | 122–131 | 118–134 | 17 |
| 5 | 16 | 161–170 | 158–173 | 16 |
| 6 | 16 | 201–210 | 197–214 | 18 |
| **Total** | | **40 core LEDs** | | **66 visible LEDs including 26 extensions** |

Ground selects Ground 2D Noise, Gradient, Depth Tide or Swirl with the weights
below. Normal `NoiseEffect` is commented out. Sky independently chooses
`SkyNoise2DEffect` or `SwirlEffect` with equal weight. Calibrated brightness overlays remain active on both.
To show calibration colours again, set `LIGHTBOX_GROUND_CALIBRATION` to true:
pixels from each physical bottom centre through its corner (inclusive) are red,
and pixels farther up each side are blue. Corner distances are editable in
`src/lightbox/config/LightboxGroundCalibrationConfig.h`. Distances count outwards
from bottom centre independently on each arm; they are not centred logical-row
indices. Current left/right distances for physical frames 3, 4, 5, and 6 are
4/1, 4/2, 4/2, and 4/3. The old frame 1 entry (6/6) is retained as a comment and
is unused. Sky keeps its usual animation during Ground calibration, and frames
1 and 2 stay off with Stars disabled.
`LIGHTBOX_GROUND_CALIBRATION` is currently false, enabling the configured Ground effect mix.
Brightness compensation remains active over the selected Ground effect.
`LightboxBrightnessOverlay` uses a grayscale multiplication mask. Physical
frame 3 (zero-based frame index 2) has a centre-brightness override of 120;
the other Ground centres retain 100. Each peak is at the midpoint of its
calibrated red bottom span. Corners remain 20 and the outer blue side ends
remain 10, with linear interpolation between anchors. For an even-length bottom
span, its two central LEDs both use that frame's centre level. The calibrated
asymmetric spans determine the peak positions rather than assuming strip index 0
is always the physical centre. A single-arm fallback tapers from its bottom centre.

Levels are editable in `src/lightbox/config/LightboxBrightnessConfig.h`.
The shared FastLED ceiling is 120, automatically chosen from the highest
configured brightness, including per-frame centre overrides. Frame 3's Ground
peak uses mask 255; default Ground centres use mask 213, corners use 43 and
ends use 21. These retain nominal levels 120 for frame 3's peak, 100 for the
other centres, 20 for corners and 10 for ends. All 66 selected Sky LEDs,
including the 40 core LEDs and 26 extensions, retain uniform brightness 5
(mask 11), with no taper. `LIGHTBOX_SKY_EDGE_BRIGHTNESS` follows
`LIGHTBOX_SKY_BRIGHTNESS`, so the extensions keep the same level when Sky
brightness changes. `LIGHTBOX_SKY_EXTENSIONS_VISIBLE` is true; setting it false
hides only the side extensions.
The direct Stars pass scales
each RGB channel by a shared brightness mask, giving white samples an
effective brightness of 90–100 on the 0–255 scale. The 120 ceiling stays fixed;
a 4-second oscillation changes only the direct Stars pixels.
Set `LIGHTBOX_STARS_BRIGHTNESS` to tune that level. Integer colour scaling may
round individual channels by one step.
The same overlay also applies while calibration colours are enabled.

Ground and Sky run through two fixed-role `LightboxSpec` and
`Renderer` instances, coordinated by `LightboxController`. Their paired scenes
start together on one 20-second clock, with 3-second fades and brightness overlays.
The startup label `Ground/Sky only` identifies the two-region pipeline with
Stars excluded. Ground chooses one effect per scene with these baseline
weights (total 100). Rainbow excludes Depth Tide before the weighted draw:

| Ground effect | Baseline weight | Non-Rainbow probability | Rainbow probability |
| --- | --- | --- | --- |
| `GroundNoise2DEffect` | 15 | 15% | 15/65 ≈ 23.08% |
| `GradientEffect` | 15 | 15% | 15/65 ≈ 23.08% |
| `DepthTideEffect` | 35 | 35% | 0% (excluded) |
| `SwirlEffect` | 35 | 35% | 35/65 ≈ 53.85% |

For Rainbow, the remaining weights are 15, 15 and 35 (total 65); no Tide effect
is constructed for either region. Other palettes retain the full Ground mix.
Normal `NoiseEffect` remains commented out. Sky independently chooses
`SkyNoise2DEffect` or `SwirlEffect` with weights 1 and 1 (1/2 each). Consecutive
scenes can repeat an effect; the selection does not enforce a fixed rotation.

`LightboxController` makes one weighted palette choice for each paired scene
and passes that same `Palette` to both Ground and Sky. Their effect choices and
rendering remain separate. The 11-palette pool is defined in
`src/lightbox/config/LightboxPaletteConfig.h`. Rainbow has weight 30 and each
other palette has weight 17 (total 200), giving Rainbow a 15% chance and each of
the other ten an 8.5% chance. Together, the other palettes share 85%:

- Three Vibrant palettes, 8.5% each: Fir & Brass (Vibrant), Winter Dusk (Vibrant), and Juniper Mist (Vibrant).
- Six Traditional palettes, 8.5% each: Holly & Gold, Velvet Ribbon, Lantern Pine, Midnight Bells, Winter Berries, and Christmas Eve.
- Mulled Wine: 8.5%.
- The library's Rainbow palette: 15%.

Both regions use the same palette throughout each paired scene, including
when Rainbow is chosen. Their separate effects and brightness masks can render
those palette entries differently. Effects and the shared palette may repeat
on consecutive scenes. Rainbow's 15% probability comes from its weight in this
pool, with no additional Rainbow-chance draw. Nordic Linen and Rosewood are
removed from the firmware catalog and website alongside the earlier Birch &
Stone and Muted removals. All retained palette colours are unchanged.

`SwirlEffect` moves a palette gradient along each logical row, with a palette
offset between rows. The calibrated brightness overlays shape its intensity.
`src/lightbox/config/LightboxParamConfig.h` retains gentle Swirl settings for
both layouts, where Swirl is an active choice. `PARAM_IS_REVERSIBLE` is
0 for a fixed forward
direction, and `PARAM_SPEED_DIVIDER` is 50, giving a 12.8-second palette-offset
cycle.
Both 2D noise effects keep their factory defaults: X/Y scales of 64 and one
time-coordinate step per 40 ms, including the restored extension pixels at
their existing expanded row coordinates. All other effects receive no parameter overrides.
Ground's `GradientEffect` advances a palette gradient using scene progress,
with a factory-selected random starting palette index and density variation.
Its `GroundNoise2DEffect` uses the centred matrix crop described below.
`DepthTideEffect` moves a broad colour wave through physical frame depth,
filling each raw Ground row uniformly before brightness calibration; it uses no
effect parameters. Ground and Sky keep separate effect instances while sharing
the paired scene clock.
Normal `NoiseEffect` remains available but inactive. Its factory defaults are
noise scale 40–79 and speed divider 10–29; it fills each raw segment with one
palette colour before the calibrated brightness mask.

The palettes come from the public `engine/palette/StudioPalettes.h` library
header. Its `STUDIO_PALETTES` catalog holds twelve baked 16-colour palettes, with
576 RGB colour bytes in total: three Other, three Vibrant and six Traditional.
Their bytes match the canonical Palette Studio web presets and the approved
Traditional preview entries.
The generator uses those presets directly, with no firmware-only coefficient overrides.
The single coefficient source is `web/palette-studio/model.js` in the paired
`LED-Segments` checkout. The `lightbox` build's
`pre:` hook, `scripts/sync_studio_palettes.py`, runs its canonical generator and
updates both the Studio and paired firmware headers automatically. The source
checkout is configured by `custom_palette_source_dir` (currently
`../LED-Segments`, relative to this project), or overridden by
`LIGHTBOX_PALETTE_SOURCE_DIR`. Missing source or Node stops the build; the hook
does not download dependencies or fall back to a stale catalog. CI checks the
web/header parity. The firmware uses the baked RGB entries directly; manual
copying and separate firmware coefficient overrides are unnecessary.

Stars is currently disabled. Its retained renderer can directly animate all
35 LEDs on frame 1 (physical indices `0–34`) with no Spec, Renderer, scene or fade buffers.
`renderLightboxStars(state, elapsed, output, outputSize, starCount, sparkleEnabled)`
updates the bounded output in place. The optional final argument defaults to
`LIGHTBOX_STARS_SPARKLE_ENABLED`, currently true. The controller keeps its
`LightboxStarsState` and first-update timestamp for the life of the display.
The state holds a persistent noise field, timing and a private random sequence.
In full mode Stars can run after Ground/Sky composition without resetting at
their scene changes. Set `LIGHTBOX_STARS_ONLY` false to run full mode, and set
`LIGHTBOX_STARS_ENABLED` to choose whether Stars joins it.

If Stars is enabled, its moving RGB noise uses the shared original Frosted Night palette from
`StudioPalettes.h`, preserving its white, blue and gray colours. Adjacent LEDs
sample the field 64 coordinate units apart; time advances one step per 40ms and
the horizontal origin advances one unit per 4ms. Sampling uses
`LINEARBLEND_NOWRAP`. The palette accessor and debug name both identify
Frosted Night; no separate grayscale palette is copied into the firmware.

When Stars is enabled, its retained sparkle mask chooses three dark clusters independently on each
blackout. Each length is randomly 2,3 or4 LEDs and stays fixed along with its
position throughout the 200ms off phase. A 200ms gap restores the moving base.
Clusters may cross the physical 34/0 seam, and multiple clusters have at least
one lit LED between them. Bounded outputs use fewer clusters: zero or one LED
is unmasked, two LEDs allow one 2-LED cluster, and larger outputs reserve room
for gaps. The configured maximum remains three.

Sparkle choices use a separately seeded noise field sampled at coordinate
offset 32768, with spatial scale 256 and time divider 40ms. Two samples refresh
the private selector once at each blackout onset. Changing the sparkle offset
changes mask choices while preserving the moving RGB base; unrelated global
random draws change neither stream. The offset is editable as
`LIGHTBOX_STARS_SPARKLE_NOISE_OFFSET`; `LightboxStarsState(offset)` sets it for
explicit previews.

`lightboxStarsBrightness(elapsed)` provides the gentle 4-second oscillation:
100 at 0ms,95 at 1000ms,90 at 2000ms,95 at 3000ms, then100 at 4000ms.
It scales the palette colours before black clusters are applied. The pixel
brightness mask ranges 191–213; the shared FastLED ceiling and startup fade are
unchanged. Cluster count, minimum/maximum length, off/gap timing, brightness
swing and period are editable in `src/lightbox/config/LightboxStarsConfig.h`.

The active Specs-local `SkyNoise2DEffect` varies across pixels in each row and across physical
frame depth. Time provides the animated third noise coordinate; all rows share
one sampled time per rendered frame. Frames 1 and 2 are excluded without
renumbering the physical depth coordinates.
Spatial scales default to 64 per pixel/frame (one noise cell spans four steps),
with one time-coordinate step per 40 ms. Both active 2D noise effects declare
their defaults in
`src/lightbox/effects/GroundNoise2DEffect.h` and
`src/lightbox/effects/SkyNoise2DEffect.h`; no matrix API changes are needed in
the LED-Segments library.

The active Specs-local `GroundNoise2DEffect`
samples a centred crop of a matrix whose width is its longest active
segment (currently 24 pixels), keeping the same pixel spacing on every row.
The current row lengths 21, 21, 24, and 23 have horizontal offsets 1.5, 1.5, 0,
and 0.5 pixels respectively. Half-pixel offsets keep odd-length rows centred in
the even-width matrix. Rows are cropped rather than scaled. Ground shares its
sampling code with the Sky noise effect; each instance
keeps its own field and animation state.

Ground and Sky each keep a 226-LED layer buffer. Their layout ID and name tables
are shared inline constants to avoid duplicating metadata across translation
units. Stars keeps its persistent noise field, timing, and private random state
and writes directly into the final output buffer without allocating another layer or scene.

`LightboxComposition` copies Ground and Sky pixels according to geometry
ownership into one 226-LED physical output buffer. The allocated selections are
disjoint: Ground owns 89 output LEDs and Sky owns 66 on frames 3–6. The
extensions are visible, so all 155 selected LEDs can light and all other 71
remain black. Hiding the extensions again reduces the visible selection to 129.
When Stars is enabled, its final pass overwrites all 35 LEDs of frame 1,
including its dark clusters. With Sky extensions visible, that gives 190 LEDs
that can light and 36 off; frame 2 remains off. Stars-only mode leaves all 191
LEDs on frames 2–6 black.

`src/main.cpp` registers D7 with FastLED once, applies the shared brightness ceiling once, and
sends the final output once per frame. The coordinator lives in this Specs
project and uses the library's shared palette catalog. The `lightbox` environment targets the XIAO
and uses the sibling `../LED-Segments` library checkout. Build with:

```sh
pio run -e lightbox
```
