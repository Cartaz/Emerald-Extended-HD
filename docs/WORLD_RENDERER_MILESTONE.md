# Milestone: 518-map connected world renderer — 2026-11-01

## Implementation

The former SDL prototype had two hard-coded world maps (Littleroot Town and Route 101). The new experimental executable **`mgba_sdl_world`** on Linux / **`SmeraldoHD_World.exe`** on Windows uses:

- `research/native/emerald_world.c/.h`: 518-map index from **the verified Italian BPEI map table**, including `MapHeader.mapType`, dimensions, connection records and target map IDs.
- Breadth-first search anchored to the **currently emulated map**. Orthogonal connection offsets in metatile units; refuse impossible offsets. No global atlas placement or invented stitching.
- Draw only original static ROM metatiles of map layouts intersecting the 960x640 viewport. Original gameplay frame 240x160 copied in the center every frame.
- `research/active_map_probe.h` discovers the active map using a 28-byte WRAM MapHeader comparison, without assuming fixed US ROM WRAM addresses.
- On a change of map, regenerate one reference map for camera matching and invalidate the old backdrop.
- Original artificial interior and secret-base types (8 and 9) use the real mGBA frame centered on black. Decorative nonblack ROM borders are **not yet generalized**; preserve rather than invent geometry.
- The additional scene currently covers ROM map types 1-6, including underground and underwater layouts as **static graphics**. These categories are not yet validated during live exploration.
- Never modify ROM, collision, warps, story script or save.

The original fixed two-map prototype remains available for regression.

## Tests performed with the owner's private Italian ROM

SHA-1 of the **locally supplied** dump: `1692db322400c3141c5de2db38469913ceb1f4d4`. The ROM has never been committed or included in the downloadable builds.

### Full static sweep

A native `research/rom_world_probe.c` was used to render the 960x640 center viewport of **all 518 map IDs**. No errors.

| Metric | Result |
| --- | ---: |
| Map IDs attempted | 518 |
| Map IDs rendered successfully | 518 |
| Failures | 0 |
| Test views with 2 or more geographic map layouts | 34 |
| Maximum layouts simultaneously in those sampled viewports | 5 |
| Cyclic conflict warnings **within the sampled viewports** | 0 |

**Important:** zero conflicts in the 518 sample viewports does not negate the eight known cyclical mismatches of the full outdoor connection graph, nor does it verify every player/camera position.

### Independent pixel parity

Comparisons with the earlier Python connected-map renderer, at exactly the same BPEI map and camera center (200,200) pixels, 960x640 resolution:

| Group:map | Scene | Mismatched pixels (out of 614,400) |
| --- | --- | ---: |
| 0:0 | Petalburg City | 0 |
| 0:9 | Littleroot Town | 0 |
| 0:26 | Route 111 | 0 |
| 0:50 | Underwater Route 124 | 0 |
| 24:26 | Underwater Seafloor Cavern | 0 |

These are comparisons of two **ROM-derived static renderers**, not proof of authentic runtime state for those five locations.

### Real emulation smoke tests

Running `mgba_sdl_world` against the private ROM with deterministic input in SDL dummy mode:

| Sample | Observation |
| --- | --- |
| Frame 7000 | Active map 0:9, 960x640 extended world, exact same SHA256 as previous tested compositor |
| Frame 10100 | Active map 1:0, border outside original 240x160 remains black, exact prior SHA256 |
| Full replay | 10,300 emulated frames, intro map 25:40 -> outdoor 0:9 -> house 1:0, zero crashes |

Reference outdoor RGBA SHA256: `3ef015b3867f0872ca029bf83d6cf9c4a0fe38624bc305bd7d9e91cbbdd1d59b`.

Reference indoor RGBA SHA256: `7b9e45ad6cdff1e1e50ca42de2f799b6580fd6a86babfff4e77e38ee95ef384e`.

The existing static green route edges and black missing territories remain visible, as expected. No decorative tile synthesis has been added.

### ROM-free CI

- Tests in `tests/test_native_world.c`: directional geometry, viewport intersection, inverse links and inconsistent cycles.
- [Native geometry and Python regression checks](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41301335528) succeeded.
- [Linux world SDL executable build](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41301335591) succeeded.
- [Windows world SDL executable build](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41301335563) succeeded. **Runtime on Windows physical hardware has not been tested.**
- `research/rom_world_probe.c` reproduces the static geometry audit locally, using the owner's own ROM. Never commit its raw RGBA output.

## Still not implemented/verified

1. Pixel-valid real gameplay in all 518 maps. The complete sweep checks static map geometry only.
2. Real camera matching across every possible tile set, darkness/fade, menu, surf/dive, animated tiles and warp.
3. NPC/OAM sprites, shadows, reflections, animated tiles, dynamic metatiles and weather **outside 240x160**.
4. Exact original 2x2 ROM border patterns of the 12 nonblack INDOOR maps.
5. Stable audio, save persistence, Windows playback, UI polish and actual performance on a 4K monitor.
6. Geography-aware, separately approved filling of intentionally unrendered outdoor regions.

**Status:** generalized static geography and first live SDL2 integration, NOT a complete HD game.
