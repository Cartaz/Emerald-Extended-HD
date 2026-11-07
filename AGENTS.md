# Agent guide — Pokémon Emerald Extended HD


This repository is a research/prototype project, NOT a finished emulator modification.

## LOCAL-FIRST OVERRIDE — Windows development (6 November 2026)

The authoritative working folder is now `C:\Giochi\Sviluppo\Emerald HD`. Read `README_LOCALE.md` before executing tests or fieldwork. Use the pre-existing local, SHA-1-verified BPEI user dump, `mGBA_stock` for the unmodified baseline, and `HD_prototipo` only for experimental rendering. All fieldwork and new development must take place locally unless the owner specifically requests GitHub synchronization. **Do not trigger or assume GitHub Actions, upload the user dump, or fabricate observations.**

The local 20-zone coordinator is `research/local_hoenn_20_runner.py` (launcher `Avvia_20_Zone_Locale.bat`; documentation `docs/LOCAL_HOENN_20_RUNNER.md`). It never certifies maps without genuine original-core fieldwork and independent stock evidence. The GitHub-specific encrypted boot and 20-job coordination sections below document the **previous** private CI infrastructure. They are retained for provenance, but do not supersede this local-first instruction. The old encrypted `fieldwork-inbox/secure-session/transported_save.enc.b64` remains unusable without its separate original key. A **different publicly shared Flash128 save**, obtained under `Salvataggi_privati/recuperati/public-github-emerald/` with a verified Git blob hash, has now passed genuine mGBA stock boot at Cuordilava `4:5` and is used for local Z08 diagnostic fieldwork only; do not confuse it with the former private advanced save. Preserve original-first authenticity and black unknown HD pixels exactly as described below.

## Current HD renderer bugfix gate — 7 November 2026

Read `docs/HD_RUNTIME_RENDER_FIX_2026_11_07.md` before editing the 960×640 compositor. `Avvia_Smeraldo_HD_Locale.bat` now launches the **new** `local-build/bin/SmeraldoHD_World.exe`, NOT the stale `HD_compilato_locale` executable.

- Complete DIRECTLY connected original ROM layouts beyond the vanilla 7/8-tile backup band may be shown in expanded HD mode using `emerald_world_draw_hd`, but the stock band itself must remain unchanged and second-hop/unverified pixels stay black. This is explicitly an HD presentation, not vanilla GBA buffer behavior.
- Interiors/secret bases may display only their real layout and authentic `MapLayout.border`; outside stays black. Camera must be registered against original BPEI framebuffer before revealing peripheral pixels.
- Standard BPEI dialogue may be losslessly relocated to the **bottom of the HD view** when its original framebuffer border and camera are verified. `F2` toggles the feature; `--classic-ui` preserves full original 240×160 image for emulation/parity checks. With relocation enabled, the 240×160 center has a deliberate, limited UI difference: require **27,360 non-UI original RGB pixels identical and 11,040 genuine dialogue RGB pixels identical at the bottom**. Never falsely report full-center parity on frames with a relocated HUD.
- Do NOT fabricate offscreen NPC sprites. Offscreen hardware OAM placeholders are **not characters**. A future live `ObjectEvent` renderer must match actual animation/pose/palette/priority/occlusion and be proven against native-screen examples before enabling any extra NPC.
- No new screenshots are perimeter certifications unless actual real original-core boundary steps, proper pairing and independent stock checks meet `docs/fieldwork-zones/PROTOCOLLO.md`.


## Historical GitHub Actions instructions — encrypted BPEI boot and parallel fieldwork

**For interpreting the former encrypted GitHub CI boot**, read [docs/ROM_BOOTSTRAP_BPEI.md](docs/ROM_BOOTSTRAP_BPEI.md). The **remote GitHub copy** of the ROM is an **AES-256-GCM encrypted envelope**, not a .gba; the historical Actions used `secure-rom-audit.yml` and `secure-mgba-boot.yml` + the verified memory-only loader `research/secure_mgba_boot.py`. Local work uses the already verified personal .gba dump and stock mGBA 0.10.5 instead. Do not start the old Actions. Never request, print, extract, version, or expose `EMERALD_ROM_AES256_KEY_B64` or plaintext ROM; secret access through a GitHub connection is not assumed. Boot-only test is **not** a fieldwork completion.

**20-job coordinator:** [docs/HOENN_20_JOB_COORDINATOR.md](docs/HOENN_20_JOB_COORDINATOR.md). A single authorized change to `fieldwork-control/launch.json` on `main` starts all twenty isolated zone jobs. `dry-run` validates, `live` uses the authenticated original ROM and private saves. Jobs are deterministic mGBA workers, NOT twenty AI agents. Remote zones without an authentic start must report `BLOCKED_START_OR_NO_ACCESS`; never teleport or fabricate a visit. No worker automatically pushes to `main`. **Never trigger a paid live run without explicit user instruction.**

**For parallel Hoenn reconnaissance**, see [20-zone index](docs/fieldwork-zones/INDEX.md), [mandatory protocol](docs/fieldwork-zones/PROTOCOLLO.md), and [exact 518-map assignment](docs/fieldwork-zones/manifest.json). Every zone agent uses its own `fieldwork/Zxx-...` branch, its own evidence/report namespace and its dedicated `Zxx.md` prompt. **Do not run the existing `private-fieldwork-explore.yml` as a generalized 20-zone worker:** its code/CI/report/target are currently fixed to Albanova/Route101; a scoped parameterized runner and independent QA must be verified first. No shared-`main` automatic push by competing workers. No map is complete without the rigorous real-game perimeter, collision/warp, actual frames and independent stock replay requirements in the protocol. Map entries that are unused, gated or link-only must be accounted for honestly without fabricated visits.

## Mission

Create a **fork of mGBA** that renders the Italian `Pokémon Versione Smeraldo` ROM (`BPEI`) using pixel-perfect expanded viewport (240×160 original, 480×320, 960×640), preserving the original game logic, sprite sizes, artwork, palette and save compatibility. On a 4K display the 960×640 viewport should use integer nearest-neighbour 3×; the 480×320 viewport can use 6×.

**Never modify or distribute the proprietary ROM, original game assets, BIOS, keys or save files.** The user supplies their personal dump locally. **Exception explicitly authorized for this private research repository:** screenshots captured by the user's own BPEI ROM running in mGBA (original 240×160 and HD 960×640) may be versioned as field-observation evidence under `osservazioni sul campo/`, with step/frame metadata and authenticity checks. Keep the repository **private**; do not publish the captures publicly or include raw ROM/saves/keys. The original game logic remains untouched. Supported SHA-1: `1692db322400c3141c5de2db38469913ceb1f4d4`. Do not download game ROMs.

## INVIOLABLE PRIORITY: exact original-game fidelity (mandatory gate for every change)

**Faithfulness to the unmodified Italian Pokémon Emerald BPEI ROM running in stock mGBA is priority #1; scope, visual coverage, HD aesthetics, speed and convenience are subordinate.** The expanded 480×320/960×640 area is an additional view, **never a change to the emulated GBA hardware or gameplay**. Always retain the option of viewing the unmodified 240×160 output. Treat *"100% faithful"* as a non-negotiable target, **not a claim of achievement without comprehensive evidence**.

### Original-first workflow — REQUIRED before modifying ANY code, maps, rendering policy or tests

1. **Identify the exact behavior in the original software first.** Consult `pret/pokeemerald` original implementation (specific functions/conditions; cite file/revision), inspect the relevant structures in the user's verified Italian BPEI ROM where needed, and observe stock mGBA 0.10.5 using an identical replay/save/frame wherever runtime behavior matters. English decompilation is a behavioral reference, **not proof that addresses/constants match BPEI**.
2. **Write an evidence-backed baseline BEFORE a fix** in a small `docs/` audit entry or issue: what the original does, how that was verified, differences in our current implementation, known uncertainties, and one test that fails or demonstrates the defect. If actual reference behavior is unknown, label the case `UNVERIFIED`; do not infer it solely from plausible scenery.
3. **Only then implement the minimal, isolated change.** Do not edit original ROM, collision, scripts, warp destinations, game RNG, timing, NPC positions, SRAM or audio. Preserve provenance for every HD-region pixel: `LIVE_GBA`, `ROM_LAYOUT`, `DIRECT_CONNECTION`, `ACTIVE_MAP_BORDER`, `UNKNOWN_BLACK`; never substitute pixels guessed from another map. Non-ROM decorative extension is disabled by default and never described as vanilla.
4. **Regressions are mandatory:** build/test with ROM-free synthetic fixtures and, when relevant, private BPEI / stock mGBA replay in the same frame/state. Verify the 240×160 crop pixel-for-pixel. Compare border parity, loading/connection priority, active-map changes, camera behavior and interior black. Report exact pass/fail; a C/Python cross-comparison **alone is not a comparison with the game**.
5. **Stop on uncertainty and fail closed.** If the active map, current camera, dynamic state, palette/tileset, border behavior or connection is not verified, show the authentic central mGBA frame with **black/unresolved peripheral pixels** rather than an aesthetically plausible but wrong extension. Never claim vanilla fidelity for a stitched global atlas.
6. **Report honestly:** distinguish verified in stock gameplay, derived from original code, ROM-static, synthetic test, and experimental interpretation. Record provenance, known limits, evidence links and exact test invocations in PR/commit documentation. Do not declare a 518-map runtime pass on the basis of a 518-map *static* rendering sweep.

### Particular warning: map borders and connections

`pret/pokeemerald/src/fieldmap.c` initializes **one active map** into `gBackupMapLayout`, then fills **direct** connection strips via `InitBackupMapLayoutConnections` / `Fill{North,South,East,West}Connection`; `MapGridGetMetatileIdAt` falls back to the **active map's** 2×2 border when a map-grid entry is `MAPGRID_UNDEFINED` or outside the backup buffer. It does **not** permanently combine every neighboring map's personal 7-metatile border into a shared global image. An atlas-wide 2×2-border overlay is **diagnostic only**, not proof of in-game rendering. The `MAP_OFFSET=7` ring in our 960×640 compositor is a **conservative experimental visibility cap**, not a verified camera limit across all directions and states.

**Absolute source priority:** original stock mGBA frame on verified BPEI state > behavioral implementation in matching original `pret/pokeemerald` code + validated Italian ROM data > isolated static ROM decode > synthetic-only extrapolation. Conflicts must be resolved before release.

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

## Mandatory screenshot sampling — fieldwork perimeter only

Log **every real movement** to the trace, but do **not** capture, commit or retain screenshots for interior walking steps. Keep one authentic same-frame original/HD pair **per unique actually reached coordinate on the outer ROM layout rectangle** (`x=0`, `x=width-1`, `y=0`, `y=height-1`); use `screenshot_global_steps` in map `manifest.json` as an allowlist. This geometric sampling is not evidence that all accessible collision boundaries have been walked: record obstacles, warps, and unexplored edges, do not fabricate captures, do not claim any map finished without independent stock mGBA pixel parity. Never rerun the historical unfiltered image-import workflow. Reference `docs/QA_FIELD_PERIMETER_CLEANUP_2026_11_02.md`.

## Albanova interior north wall sampling (original BPEI static evidence)

The verified Italian ROM collision layout has solid y=0 and y=1 north-wall rows in five Albanova interiors (except isolated stair/warp tiles on 1:1 and 1:3). The nearest walkable north margin is generally at **y=2**. Capturing y=2 inside group 1 maps 0-4 is permitted as genuine **physical inner frontier** evidence, in addition to the strict rectangle border. This is **not** a completion claim, and cannot be extrapolated to other rooms/routes. See `docs/QA_BPEI_ROUTE101_ROM_COLLISION_HINTS_2026_11_02.json` and confirmed read-only in-game positions. No screenshots for unrelated interior steps.

## Next development priority

1. **Integrate with live mGBA state**: identify current map group/number, camera pixel position, live tilemap and mutable graphics from emulated memory. **Verify Italian offsets** by an instrumented state experiment; do not assume English decompilation addresses.
2. Specify and implement a versioned C bridge, with real frame updates and timing (no polling from an offline PNG CLI).
3. Preserve the exact 240×160 central mGBA rendering and composite only offscreen surroundings; verify exact pixels on real mGBA screenshots/save states.
4. Add NPC sprites, shadows/reflections, animated palettes/tiles, scripts and map-state invalidation. Leave gameplay, collision, warps and save data untouched.
5. Do NOT implement any geography-aware extra terrain until stock-game visibility has been proven; guessed backdrop must be optional, provenance-marked, and disabled by default. Keep `MapLayout.border` intact for intentional artificial interiors. Verify underwater and dungeons separately.
6. Run end-to-end on the user's BPEI ROM before claiming a playable HD build.

## Review and safety requirements

- Clear provenance: `LIVE_GBA`, `ROM_LAYOUT`, `DIRECT_CONNECTION`, `ACTIVE_MAP_BORDER`, `UNKNOWN_BLACK`; mark any optional extrapolation `SYNTHETIC_BACKGROUND`, never original.
- Never present generated or guessed artwork as a screenshot from mGBA.
- Any implementation claim must link a commit, a runnable test and, where relevant, actual runtime evidence.
- Keep GitHub issues updated: #1 renderer migration, #2 connected seams, #3 reachable-viewport mask and borders, #4 mGBA integration.
- No background work without a scheduler, and no fabrication of passing tests.
