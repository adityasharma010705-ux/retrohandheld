#!/usr/bin/env python3
"""Adapt the gpSP/GBSP app to the pinned Retro-Go unified-app API."""

from pathlib import Path
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: apply_retrohandheld_gba.py PATH_TO_GBSP_ROOT PATH_TO_RETRO_GO_ROOT")

gba = Path(sys.argv[1]).resolve()
retro = Path(sys.argv[2]).resolve()
main = gba / "main" / "main.c"
if not main.is_file():
    raise SystemExit(f"GBA source not found: {main}")

src = main.read_text(encoding="utf-8")

old_init = """    app = rg_system_init(&(const rg_config_t){
        .sampleRate = AUDIO_SAMPLE_RATE,
        .frameRate = 60,
        .storageRequired = true,
        .romRequired = true,
        .handlers = {
            .loadState = &load_state_handler,
            .saveState = &save_state_handler,
            .reset = &reset_handler,
            .screenshot = &screenshot_handler,
            .event = &event_handler,
            .options = &options_handler,
        },
    });
"""
new_init = """    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };
    /* The RetroHandheld image initializes Retro-Go once in its shared boot
     * dispatcher. Reuse that instance rather than initializing it twice. */
    app = rg_system_reinit(AUDIO_SAMPLE_RATE, &handlers, NULL);
"""
if old_init in src:
    src = src.replace(old_init, new_init, 1)
elif new_init not in src:
    raise SystemExit("GBA startup block changed; refusing unsafe API patch")

# The pinned Retro-Go API uses a boolean blocking argument and exposes the
# display queue state through rg_display_sync(false), not rg_display_is_busy().
src = src.replace("rg_display_is_busy()", "(!rg_display_sync(false))")
src = src.replace("rg_display_sync();", "rg_display_sync(true);")

main.write_text(src, encoding="utf-8")

# Register GBA in the existing single-image launcher partition.
apps = retro / "launcher" / "main" / "applications.c"
if not apps.is_file():
    raise SystemExit(f"Retro-Go launcher source not found: {apps}")
text = apps.read_text(encoding="utf-8")
import re
matches = list(re.finditer(r'^\s*application\(([^\n]*?"gba"[^\n]*?)\);', text, re.MULTILINE))
if len(matches) != 1:
    raise SystemExit(f"Expected one GBA launcher registration, found {len(matches)}")
line = matches[0].group(0)
if re.search(r',\s*"retro-core"\s*,\s*[0-9]+\);$', line):
    # The main overlay already moved GBA into the unified partition.
    updated = line
elif re.search(r',\s*"gbsp"\s*,\s*[0-9]+\);$', line):
    updated = re.sub(r',\s*"gbsp"\s*,\s*([0-9]+);$', r', "retro-core", \1);', line)
else:
    raise SystemExit("GBA launcher registration has an unexpected partition")
text = text.replace(line, updated, 1)
apps.write_text(text, encoding="utf-8")

print("Applied GBA API compatibility patch for unified Retro-Go app.")
