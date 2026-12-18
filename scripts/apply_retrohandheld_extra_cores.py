#!/usr/bin/env python3
"""Adapt pinned Neo Geo Pocket and WonderSwan apps for the unified Retro-Go image."""
from pathlib import Path
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: apply_retrohandheld_extra_cores.py PATH_TO_EXTRA_CORE_REPO PATH_TO_RETRO_GO_ROOT")

root = Path(sys.argv[1]).resolve()
retro = Path(sys.argv[2]).resolve()

for rel in ("ngp/main/main.c", "oswan/main/main.c"):
    path = root / rel
    if not path.is_file():
        raise SystemExit(f"Extra emulator frontend missing: {path}")
    src = path.read_text(encoding="utf-8")
    count = src.count("rg_system_init(")
    if count != 1:
        raise SystemExit(f"Expected one rg_system_init call in {rel}, found {count}")
    # Reuse the shared Retro-Go instance initialized by retrohandheld_boot.c.
    path.write_text(src.replace("rg_system_init(", "rg_system_reinit(", 1), encoding="utf-8")

apps = retro / "launcher" / "main" / "applications.c"
if not apps.is_file():
    raise SystemExit(f"Retro-Go launcher source missing: {apps}")
text = apps.read_text(encoding="utf-8")
anchor = '    application("Nintendo Gameboy Advance", "gba", "gba zip", "retro-core", 0);'
if text.count(anchor) != 1:
    raise SystemExit("Expected exactly one unified GBA launcher registration")
if 'application("Neo Geo Pocket", "ngp"' not in text:
    extra = anchor + '\n    application("Neo Geo Pocket", "ngp", "ngp ngc zip", "retro-core", 0);\n    application("WonderSwan", "ws", "ws wsc zip", "retro-core", 0);'
    text = text.replace(anchor, extra, 1)
apps.write_text(text, encoding="utf-8")
print("Adapted both extra frontends and registered NGP/WS launcher tabs.")
