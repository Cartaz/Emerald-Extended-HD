# Agent guide — Pokémon Emerald Extended HD

This repository is a research/prototype project, NOT a finished emulator modification.

## Mission

Create a **fork of mGBA** that renders the Italian `Pokémon Versione Smeraldo` ROM (`BPEI`) using pixel-perfect expanded viewport (240×160 original, 480×320, 960×640), preserving the original game logic, sprite sizes, artwork, palette and save compatibility. On a 4K display the 960×640 viewport should use integer nearest-neighbour 3×; the 480×320 viewport can use 6×.

**Never modify or distribute the proprietary ROM, game assets, BIOS or save files.** The user supplies their personal dump locally. Supported SHA-1: `1692db322400c3141c5de2db38469913ceb1f4d4`. Do not download game ROMs.

## Implemented and verified

- `research/rom_audit.py` validates the Italian dump, inventories 518 maps/34 groups, and parses 134 cardinal map connections.
- `research/emerald_render.py` decodes static tilesets/palettes/metatiles to RGBA8888 and writes PNG with the standard library; `--border rom` previews the original 2×2 pattern (runtime verification pending).
- `research/native/emerald_map.c/.h` is the native C static decoder.
- `research/compare_native.py` checks Python vs C pixel parity locally. **518/518** Italian maps matched at 240×160 with (+3,+7) camera offset. This is NOT an mGBA comparison.
- `research/connected_render.py` composes intersecting map layouts anchored to the ACTIVE map using ROM connection offsets. Supports local seam preview; this is NOT live game rendering.
- `tests/` contains synthetic ROM tests with no Nintendo assets; `.github/workflows/research.yml` runs them on GitHub Actions.
- `data/` has metadata-only CSV inventory and classification of all maps, including indoor-black-border decisions. See `docs/INTERNALS_POLICY.md`.
- `docs/CONNECTION_AUDIT.md` reports four pairs of cyclic alignment mismatches (32px). Do NOT force all maps into one global rectilinear atlas.

## Commands

```bash
python -m unittest discover -s tests -v
python research/validate_catalog.py
python research/rom_audit.py --rom "/private/Emerald-Italy.gba" --output local-output
python research/compare_native.py --rom "/private/Emerald-Italy.gba" --output local-output/compare.json
python research/connected_render.py --rom "/private/Emerald-Italy.gba" --group 0 --map 0 --width 960 --height 640 --output local-output/map.png
```

Python 3.12+ required. GCC available for native C tests; pure-Python renderer uses no third-party packages. Tests must pass without the commercial ROM (use synthetic fixtures).

## Next development priority

1. **Integrate with live mGBA state**: identify current map group/number, camera pixel position, live tilemap and mutable graphics from emulated memory. **Verify Italian offsets** by an instrumented state experiment; do not assume English decompilation addresses.
2. Specify and implement a versioned C bridge, with real frame updates and timing (no polling from an offline PNG CLI).
3. Preserve the exact 240×160 central mGBA rendering and composite only offscreen surroundings; verify exact pixels on real mGBA screenshots/save states.
4. Add NPC sprites, shadows/reflections, animated palettes/tiles, scripts and map-state invalidation. Leave gameplay, collision, warps and save data untouched.
5. Apply geography-aware extra terrain ONLY where actually renderable and ONLY as non-interactive backdrop. Keep `MapLayout.border` intact for intentional artificial interiors. Verify underwater and dungeons separately.
6. Run end-to-end on the user's BPEI ROM before claiming a playable HD build.

## Review and safety requirements

- Clear provenance: `ROM`, `CONNECTED_ROM`, `ROM_BORDER`, `SYNTHETIC_BACKGROUND`, `UNRESOLVED`.
- Never present generated or guessed artwork as a screenshot from mGBA.
- Any implementation claim must link a commit, a runnable test and, where relevant, actual runtime evidence.
- Keep GitHub issues updated: #1 renderer migration, #2 connected seams, #3 reachable-viewport mask and borders, #4 mGBA integration.
- No background work without a scheduler, and no fabrication of passing tests.
