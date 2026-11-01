# Hoenn — original-first gameplay exploration with advanced saves

Date: 2026-11-01. Status: **one private save recovered and validated; ROM-free Linux/Windows builds PASS; runtime traversal NOT performed**.

## Selected single save for exploration

User selected whichever save was easiest. Use only `Pokemon - Versione Smeraldo (Italy).st2.gz` (the uploaded GBASTATE archive). It contains an unambiguous embedded 128KiB Flash image at decompressed byte offset **396590**; read-only extraction produced `smeraldo_st2_flash128_recovered.sav` with two complete sector generations, counter **481** (latest) and **480** (previous), both 14/14 checksums valid. The original .st2.gz and save remain private, outside GitHub. `Angelo - Pokemon Smeraldo.zip` is not used.

### Actual reproducible executable commands

Build Linux or Windows binaries from GitHub Actions, or compile mGBA 0.10.5 plus the local scout according to `.github/workflows/build-local-scout.yml`. The sample commands below are Linux, run from the repository root, with the user's own verified Italian BPEI dump.

```bash
# Static save recovery, without ROM. Script writes to a private folder.
python3 research/save_recovery.py \
  --state-gz "/private/Pokemon - Versione Smeraldo (Italy).st2.gz" \
  --out-dir local-output/private-save

# First controlled 10,000-frame playthrough with map-change tracing.
# All ROM data is supplied to the program through stdin in local memory.
python3 research/run_private_exploration.py \
  --rom "/private/Pokemon - Versione Smeraldo (Italy).gba" \
  --save local-output/private-save/smeraldo_st2_flash128_recovered.sav \
  --binary ./dist/mgba_local_scout --frames 10000 \
  --output local-output/headless-run

# Interactive experiment, including keyboard movement. Press Esc to close.
python3 research/run_private_exploration.py \
  --rom "/private/Pokemon - Versione Smeraldo (Italy).gba" \
  --state "/private/Pokemon - Versione Smeraldo (Italy).st2.gz" \
  --binary ./dist/mgba_sdl_world --frames 0 \
  --output local-output/interactive-run
```

Controls: arrows = directions; `Z` = A, `X` = B, Enter = Start, Backspace = Select. The HTML/HD mode is still experimental: stock mGBA renders the canonical central 240×160 framebuffer. The expanded periphery lacks sprites and various dynamic effects, so never call this validated 960×640 gameplay.

The launcher checks the entire BPEI ROM SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`, validates the private Flash save, temporarily loads it in mGBA, and generates `map_coverage.json` and `mGBA_private_run.log` locally. Map observations alone do not certify reachability or camera/pixel parity.

### CI status

- Linux scout + SDL world build **PASS**: [Actions run 41350690337](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41350690337).
- Windows HD SDL build **PASS**: [Actions run 41350518801](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41350518801).
- Research Python and synthetic tests **PASS**: [Actions run 41350839491](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41350839491).
- **NOT RUN**: actual BPEI + recovered save traversal, surf/dive/waterfall, flight, and bike scenarios. No private commercial ROM is included in this local runtime environment. No 518-map gameplay completion claim.

## Private save intake (no save files committed)

- Snapshot in a gzip wrapper: raw header `GBASTATE`, version 4, game code `BPEI`, decompressed length 527,992 bytes. This is **not proven to be an mGBA-compatible savestate**. Source emulator and importer need verification.
- Separate ZIP contains a 65,536-byte `.sav` (noncanonical for Pokémon Emerald Flash128, normally 131,072 bytes).
- Read-only Gen III sector audit: 16/16 sector signatures and data checksums consistent; complete latest generation **counter 25** contains all section IDs 0 through 13; older counter 24 has two extra sections (3 and 4). This is evidence of structural consistency **not** a runtime load pass, legitimacy of event flags, or verified items/HMs.
- Keep uploaded saves private, unmodified. Do not upload them to GitHub or CI artifacts. Treat any conversion as an isolated experiment on a copy only.

## Blocking prerequisites

1. Provide the verified personal Italian `BPEI` ROM in the private testing environment; SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`.
2. Test the `GBASTATE` snapshot in the correct source emulator; do not rename or import blindly as native mGBA state. Separately attempt the 64 KiB .sav on a copy, checking for load errors, save integrity and full playability. Resolve Flash128 format before any write.
3. Use stock mGBA 0.10.5 as the fidelity baseline and the same verified ROM, starting position, input trace and frame for the extended viewport implementation.
4. Inspect actual badges, HMs, held items, event tickets, and both bicycles from the loaded game; **never assume** capabilities from the words “advanced save”.

## Traversal matrix — evidence required for each reachable map

| Feature | Tests |
|---|---|
| Cities, routes, connections | cardinal borders, camera, warps, doors, collision |
| Surf and coastlines | surf launch/landing, island and route transitions, water edges |
| Dive and underwater | underwater tiles, transitions, surfacing and visual parity |
| Waterfall and currents | ascent/descent and forced movement frame-by-frame |
| Cut, Strength, Rock Smash, Flash | real interactions, dynamic metatiles and darkness |
| Mach Bike | speed, inclines, special floors, collision, scroll |
| Acro Bike | hopping, wheelies, rails and special route obstacles |
| Caves, towers, special regions | multiple floors, ladders, weather, fog/darkness, scripts |
| Interiors | black border, 2x2 ROM border phase, door transitions |
| Secret bases, event islands, Battle Frontier, tides | verify unlock flags and accessibility; otherwise mark blocked |

The static ROM inventory contains **518 map references**; not all are reachable from one particular save. Test states are:
`VISITED_STOCK`, `VISITED_HD`, `PIXEL_MATCH_CENTER`, `OFFSCREEN_VERIFIED`, `STATIC_ONLY`, `BLOCKED_BY_EVENT`, `NOT_VISITED`, `UNVERIFIED`.

For every visit log `map_group`, `map_number`, camera/player coordinates, movement mode, action, input/frame sequence, active-map connections and warp, baseline and extended screenshots (private), 240x160 central pixel hash and relevant peripheral provenance. Do not use memory teleport as a substitute for physically traversing a location.

## Acceptance gates

- Original mGBA logic, coordinates, collision, scripts, save, event flags and RNG remain untouched.
- 240x160 viewport crop matches stock mGBA **pixel-for-pixel** on comparable frames. Outside that region use only validated ROM layout / direct connection / current map border and proven live state; otherwise black.
- Screenshots and runtime traces are **private**; commit sanitized counts and pass/fail summaries, not ROM graphics/saves.
- A static sweep of 518 maps **does not** count as 518 maps played in-game. Test every reachable state and mark unreachable/unverified honestly.
- Current repository HD prototype is not a generalized, fully rendered end-to-end emulator. Do not claim complete gameplay validation until runnable evidence exists.

## Source of truth

- Repository `AGENTS.md`, `docs/STATUS.md`, `docs/INGAME_960_FIRST_MILESTONE.md`.
- pret/pokeemerald `src/fieldmap.c`, `src/save.c`, `include/save.h`.
- mGBA GBA state layout: https://github.com/mgba-emu/mgba/blob/master/include/mgba/internal/gba/serialize.h
- mGBA scripting: https://mgba.io/docs/scripting.html
- Generation III save structure: https://bulbapedia.bulbagarden.net/wiki/Save_data_structure_(Generation_III)

This document is a plan and read-only preflight record, **not** a successful in-game run.
