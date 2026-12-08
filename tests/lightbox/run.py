#!/usr/bin/env python3
"""Run native tests against actual Lightbox layers and the paired library."""

import argparse
import os
from pathlib import Path
import platform
import subprocess
import tempfile


def main():
    test_dir = Path(__file__).resolve().parent
    specs_repo = test_dir.parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fastled-src", default=os.environ.get("FASTLED_SRC"),
                        help="Installed FastLED 3.10.x src directory (or FASTLED_SRC)")
    parser.add_argument("--library-src", type=Path,
                        default=specs_repo.parent / "LED-Segments/src")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    if not args.fastled_src:
        parser.error("set FASTLED_SRC or pass --fastled-src; dependencies are never downloaded")
    fastled = Path(args.fastled_src).resolve()
    library = args.library_src.resolve()
    lightbox = specs_repo / "src/lightbox"
    for path in (fastled / "FastLED.h", fastled / "fl/fill.cpp",
                 library / "engine/render/Renderer.cpp", lightbox / "LightboxController.cpp"):
        if not path.is_file():
            parser.error(f"missing source file: {path}")
    flags = ["-std=c++17", "-O1", "-g", "-ffunction-sections", "-fdata-sections",
             "-DFASTLED_STUB_IMPL", "-DD7=7", "-include", str(test_dir / "host_shim.h"),
             "-I", str(library), "-I", str(lightbox),
             "-I", str(fastled / "platforms/stub"), "-I", str(fastled)]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
    sources = [test_dir / "LightboxRegression.cpp",
               *[lightbox / name for name in ("LightboxSpec.cpp", "LightboxLayer.cpp",
                                               "LightboxComposition.cpp", "LightboxController.cpp", "LightboxGroundProfile.cpp", "LightboxSkyProfile.cpp",
                                               "overlays/LightboxBrightnessOverlay.cpp",
                                               "effects/SkyNoise2DEffect.cpp", "effects/GroundNoise2DEffect.cpp",
                                               "effects/DepthTideEffect.cpp",
                                               "effects/LightboxNoiseField.cpp", "effects/GroundCalibrationEffect.cpp",
                                               "LightboxStars.cpp")],
               *[library / name for name in ("effects/none/NoEffect.cpp", "transitions/none/NoTransition.cpp",
                   "effects/linear/gradient/GradientEffect.cpp",
                   "effects/linear/noise/NoiseEffect.cpp",
                   "effects/linear/swirl/SwirlEffect.cpp",
                   "overlays/none/NoOverlay.cpp", "transitions/fade/FadeTransition.cpp",
                   "engine/displayspec/config/LayoutConfig.cpp", "engine/render/Renderer.cpp",
                   "engine/render/renderable/Renderable.cpp", "engine/mirror/Mirror.cpp",
                   "engine/utils/Blending.cpp")],
               *[fastled / name for name in ("fl/colorutils.cpp", "colorpalettes.cpp",
                                               "hsv2rgb.cpp", "lib8tion.cpp", "noise.cpp")]]
    cxx = os.environ.get("CXX", "clang++")
    with tempfile.TemporaryDirectory(prefix="lightbox-layer-test-") as temp:
        build = Path(temp)
        fill_object = build / "fastled-fill.o"
        fill_flags = ["-fno-sanitize=shift-base"] if args.sanitize else []
        commands = [
            [cxx, *flags, *fill_flags, "-c", str(fastled / "fl/fill.cpp"), "-o", str(fill_object)],
            [cxx, *flags, *map(str, sources), str(fill_object),
             "-Wl,-dead_strip" if platform.system() == "Darwin" else "-Wl,--gc-sections",
             "-o", str(build / "lightbox-regression")],
        ]
        for command in commands:
            result = subprocess.run(command, capture_output=True, text=True)
            if result.returncode:
                print(result.stdout + result.stderr)
                raise SystemExit(result.returncode)
        env = dict(os.environ)
        if args.sanitize:
            env.setdefault("UBSAN_OPTIONS", "halt_on_error=1")
            if platform.system() == "Darwin":
                env.setdefault("ASAN_OPTIONS", "detect_leaks=0")
        subprocess.run([str(build / "lightbox-regression")], env=env, check=True)


if __name__ == "__main__":
    main()
