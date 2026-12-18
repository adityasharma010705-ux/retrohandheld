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
    src = src.replace("rg_system_init(", "rg_system_reinit(", 1)
    if rel == "ngp/main/main.c":
        # The pinned NGP frontend targets a newer Retro-Go API than this build:
        # screenSync and rg_system_exit_called are absent in the pinned runtime.
        if src.count("  app->screenSync = 1;") != 1:
            raise SystemExit("Expected one unsupported NGP screenSync assignment")
        src = src.replace("  app->screenSync = 1;\\n", "", 1)
        if src.count("while (!rg_system_exit_called()) {") != 1:
            raise SystemExit("Expected one unsupported NGP exit-poll loop")
        src = src.replace("while (!rg_system_exit_called()) {", "while (1) {", 1)
        if src.count("  rg_system_exit();\\n}") != 1:
            raise SystemExit("Expected one trailing NGP rg_system_exit call")
        src = src.replace("  rg_system_exit();\\n}", "}", 1)
    if rel == "oswan/main/main.c":
        # This Retro-Go revision has no rg_system_exit_called() API.
        # System exit/switch helpers are noreturn, so keep the emulation loop
        # active until a handler transfers control.
        if src.count("    if (rg_system_exit_called())\n      break;") != 1:
            raise SystemExit("Expected one unsupported WonderSwan exit-poll block")
        src = src.replace("    if (rg_system_exit_called())\n      break;\n", "", 1)
        if src.count("  rg_system_exit();\n}") != 1:
            raise SystemExit("Expected one trailing WonderSwan rg_system_exit call")
        src = src.replace("  rg_system_exit();\n}", "}", 1)
    path.write_text(src, encoding="utf-8")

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
# Genesis and fMSX already ship with the pinned Retro-Go source tree.
for rel in ("gwenesis/main/main.c", "fmsx/main/main.c"):
    path = retro / rel
    if not path.is_file():
        raise SystemExit(f"Built-in emulator frontend missing: {path}")
    src = path.read_text(encoding="utf-8")
    count = src.count("rg_system_init(")
    if count != 1:
        raise SystemExit(f"Expected one rg_system_init call in {rel}, found {count}")
    path.write_text(src.replace("rg_system_init(", "rg_system_reinit(", 1), encoding="utf-8")

# Move both existing optional upstream launcher entries into the unified app
# partition; they must not refer to separate partition images in this build.
for old, new in (
    ('    application("Sega Mega Drive", "md", "md gen bin zip", "gwenesis", 0);',
     '    application("Sega Mega Drive", "md", "md gen bin zip", "retro-core", 0);'),
    ('    application("MSX", "msx", "rom mx1 mx2 dsk", "fmsx", 0);',
     '    application("MSX", "msx", "rom mx1 mx2 dsk", "retro-core", 0);'),
):
    if text.count(old) != 1:
        raise SystemExit(f"Expected exactly one launcher entry: {old}")
    text = text.replace(old, new, 1)

apps.write_text(text, encoding="utf-8")
print("Adapted NGP, WonderSwan, Genesis and MSX frontends for unified image.")
