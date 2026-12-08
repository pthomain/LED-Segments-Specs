# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pierre Thomain
"""Generate Lightbox's baked palettes from Palette Studio before compilation."""

import os
from pathlib import Path
import shutil
import subprocess

Import("env")

project = Path(env.subst("$PROJECT_DIR")).resolve()
configured = os.environ.get("LIGHTBOX_PALETTE_SOURCE_DIR") or env.GetProjectOption(
    "custom_palette_source_dir", "../LED-Segments"
)
source = Path(configured).expanduser()
if not source.is_absolute():
    source = project / source
source = source.resolve()
generator = source / "tools/generate-studio-palettes.mjs"
catalog = source / "web/palette-studio/model.js"
target = project.parent / "LED-Segments/src/engine/palette/StudioPalettes.h"

if not generator.is_file() or not catalog.is_file():
    raise RuntimeError(
        f"Palette Studio source is missing at {source}. Set custom_palette_source_dir "
        "or LIGHTBOX_PALETTE_SOURCE_DIR to its LED-Segments checkout."
    )
if not target.parent.is_dir():
    raise RuntimeError(f"Paired LED-Segments palette directory is missing: {target.parent}")
node = shutil.which(os.environ.get("NODE", "node"))
if not node:
    raise RuntimeError("Node.js is required to synchronize Palette Studio presets before building.")

# Refresh both the canonical committed header and the paired firmware checkout.
# The generator preserves modification times when the bytes are already current.
subprocess.run([node, str(generator)], cwd=source, check=True)
canonical_header = source / "src/engine/palette/StudioPalettes.h"
if target.resolve() != canonical_header.resolve():
    subprocess.run([node, str(generator), "--output", str(target)], cwd=source, check=True)
print("Lightbox palettes synchronized from " + str(catalog))
