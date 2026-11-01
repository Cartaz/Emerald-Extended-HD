# Hoenn — original-first gameplay exploration with advanced saves

Date: 2026-11-01. Status: **preflight completed; runtime traversal NOT performed**.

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
