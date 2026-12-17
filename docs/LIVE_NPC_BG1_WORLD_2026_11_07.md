# HD renderer: original live sprite animation, OBJ palette and BG1 (7 November 2026)

## Authority and scope

All real-frame tests use the user's SHA-1 verified **Italian BPEI dump** with two **independent original mGBA 0.10.5 processes**; no gameplay, camera/script, ROM, SRAM or save modifications. Only additional pixels outside the native centered 240×160 output are composed. The target remains full fidelity, **not yet achieved**.

Relevant original sources:
- https://github.com/pret/pokeemerald/blob/master/include/sprite.h — sprite layout, animation state and subpriority
- https://github.com/pret/pokeemerald/blob/master/src/sprite.c — `AnimateSprite`, `BuildSpritePriorities`, `SortSprites`, OBJ palette loading
- https://github.com/pret/pokeemerald/blob/master/include/global.fieldmap.h — ObjectEvent sprite reference and flags
- https://github.com/pret/pokeemerald/blob/master/src/field_camera.c — NORMAL/SPLIT use BG1; COVERED uses BG2
- https://github.com/pret/pokeemerald/blob/master/src/tileset_anims.c — real-time tile graphics updates to BG VRAM
- https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c — single active map, direct links, border rules

## Verified milestone

1. At Albanova frame 7300, actual animated sprite/frame (not idle pose guessed from facing) plus native subpixel placement and ROM graphics reproduce **2,169/2,169 opaque visible native pixels exactly**, in 3 separate original sprites. The fourth actor is offscreen and cannot be compared directly in that frame.
2. Original EWRAM bases independently identified: `ObjectEvents=0x02037350`, `gSprites=0x02020630`, including 3/3 events on frame 7000 and 4/4 on 7300. Only authentic current Sprite animation command data is used. ObjectEvent.invisible and offScreen flags distinguish script-hidden actors from native viewport culling.
3. At frame 7300, four OBJ palettes in original hardware palette RAM **all equal their ROM asset references: 16/16 entries each**. The current HD sprite painter reads the live hardware OBJ palette bank, permitting fades and palette state when the Sprite remains active. Synthetic test proves it is not forced to the ROM's frozen palette.
4. Original BG1 alpha mask is reconstructed from actual ROM map layers and `metatileAttributes`, with **NORMAL/SPLIT foreground and COVERED transparent** according to original `field_camera.c`; the BG1 priority register and each sprite's OBJ priority determine masking. Direct neighbors are handled using genuine map connections/finite backup geometry; unknown pixels remain unresolved. In original Albanova frame 7000, **17,485 BG1 mask opaque pixels** in the 960×640 diagnostic canvas. Synthetic tests exercise masks and finite connections, not wholesale native-game pixel identity of foreground.
5. Same-frame original-first QA on the compiled HD build: Albanova frame 7000 draws **one extra original event (218 pixels)**; Cuordilava Center frame 1700 draws **two extra original events (350 pixels)**, with **0 RGB differences in the 38,400 native center pixels** in both. Both are scoped sample checks, not 518-map approvals.
6. The five-scene original parity suite `Verifica_Parita_HD_Locale.bat` passed at frames **420, 7000, 7300, 10700, 1600**. Dialogue scenes retain **27,360 identical original upper pixels** and **11,040 identical original dialogue pixels relocated to HD bottom**. Frames without moved dialogue retain all **38,400** center pixels. Houses and Pokemon Center use original ROM interiors; this does not claim all interior maps checked.
7. The ROM-free synthetic suite passed **152/152, 0 skipped** after giving Python the installed MinGW compiler in PATH. The independent isolated stage executable `local-build/bin/SmeraldoHD_World_STAGE.exe` also passed native frame 7300 dialogue parity and Cuordilava extra-NPC check. Local-only diagnostic and screenshots live under `local-output/` and are not uploaded.
8. Separate read-only BG VRAM reconnaissance on Albanova original stock frame 7300: BG1/2/3 control registers use character base **0**, priorities **1/2/3**. **13/13 available sampled 4bpp VRAM tile images matched their ROM loaded graphics byte-for-byte via FNV-1a hash**; two higher tile indices have no corresponding original tileset data. This is proof of source alignment in that frame, **not** proof dynamic tile rendering has been implemented.

## Isolated testing without stomping concurrent builds

The optional `--hd-bin local-build/bin/SmeraldoHD_World_STAGE.exe` flag in `research/local_sdl_parity.py` and `research/verify_hd_npc_local.py` selects an independently built binary while keeping original ROM/save and normal live launcher unchanged. A direct GCC build helper is kept locally at ignored `local-output/build_hd_stage.sh`. Do **not** start parallel CMake/Ninja reconfiguration into the same build folder: a concurrent compilation previously hit `ninja: error: failed recompaction: Permission denied`.

## Remaining fidelity gaps — NOT verified

- Original engine may have already **despawned** other ObjectEvents outside the GBA hardware view. Do not recreate them from static ROM templates without authentic runtime visibility/positions, event flags and animation semantics. Loaded-but-offscreen actors are supported; unloaded actors remain unknown.
- **Animated map tiles, runtime metatile modifications, weather and hardware BG palette effects** are not yet reproduced across every offscreen pixel; the compositor still reads static ROM terrain. VRAM hash reconciliation is a prerequisite, not a renderer fix.
- All screen sprites (including reflections, bike/surfing partners, field effects) and exact OAM sorting/overlapping by priority are not yet exhaustively emulated outside native GBA view.
- Source ROM BG1 occlusion is verified structurally and by synthetic tests; comprehensive same-frame NPC-behind-tree live screenshot parity is missing.
- **0/518 fully walked and independently certified perimeter maps**. 518/518 static ROM indexing is not 518/518 gameplay fieldwork.

All completion claims must be scoped to the concrete evidence above; keep unresolved pixels black or unmodified rather than inventing world/NPC content.

## Runtime OBJ VRAM correlation and OAM ordering (additional 7 Nov checks)

- The independent read-only original mGBA probe now verifies the currently active sprite image against original OBJ VRAM at GBA bus address 0x06010000 plus the Sprite's genuine OAM tile number. On Albanova at frames 7000, 7140 and 7300, **11/11 eligible sprites matched their decoded ROM frame**, including the NPC originally marked offScreen. A total of **5,504/5,504 image bytes** matched (3 + 4 + 4 original Sprite records). This is a bounded validation of actual runtime graphics, not permission to spawn absent ObjectEvents. See local-output/sprite-vram-frame-*.json (private, ignored).
- HD NPC compositor now collects eligible actual Sprite records and composites them **back-to-front**, with priority key identical in kind to the original sprite.c (OAM.priority << 8 | subpriority). With equal priority, the greater unwrapped screen Y is drawn later (in front). The spriteId is the deterministic last tie-break. Synthetic ordering, flip, BG1 and live palette assertions all pass.
- The extended same-frame original first checks at frames 7140 and 7250 have 0 differences in 27,360 non-dialogue GBA pixels and 0 differences in the 11,040 dialogue pixels moved to the HD bottom; at both frames one authentic extra NPC is drawn (167 pixels). Both scenes and all existing synthetic tests remain green after the sort. Full five-scenario parity was re-run after this change (see local-output and _migration/private QA).
- This sorting matches the original fixed-function OAM depth semantics for currently represented characters, but background BG2 priority, special sprite effects and NPCs despawned by original gameplay remain unresolved.

## Finalized live OBJ VRAM readback gate

The real GBA Object VRAM is read from emulator bus address 0x06010000 plus the authenticated OAM tile number. On original BPEI frames 7000, 7140 and 7300, 11 Sprite observations (3 + 4 + 4, including offscreen actors) reproduced 5,504/5,504 current animation bytes exactly. The extra 960x640 renderer now takes the actual verified GBA VRAM tile bytes and the live OBJ palette instead of merely projecting a guessed idle picture. It rejects an unsupported 8bpp/usingSheet pose or even a single mismatch between currently selected ROM animation and loaded VRAM, leaving that actor unknown rather than painting stale graphics. Synthetic corruption/bounds checks included. Albanova 7000: 1 extra NPC 218 pixels; Cuordilava 1700: 2 extra NPC 350 pixels; no native central RGB differences. Full five-scene parity was re-run after enabling this gate. ROM, game RAM and saves remain read-only.

## Additional experimental live terrain renderer (same day)

The original renderer code in `pret/pokeemerald/src/tileset_anims.c` writes updated 4bpp tile graphics directly to BG VRAM. The new read-only `research/native/live_background.h` captures 32 KiB tile graphics plus 256 live BG palette entries from mGBA. It requires verified BG1/2/3 all use charbase 0 and 4bpp (otherwise fails closed). Metatile IDs and map geometry still come solely from the verified original BPEI ROM. **Only original active-map layout pixels** are replaced; unverified connected layouts are not reconstructed from another tileset. Current alpha mask for BG1 can likewise read live top layer. No core/game/ROM modification.

This is **experimental and opt-in**, using `SM_LIVE_BG=1` in the environment before launching. Default behavior is unchanged until authentic terrain animation pixel parity is established. The RGBA overlay is regenerated only when the original GPU VRAM/palette contents or camera change (byte-wise comparison, no speculative animation timing). The previously validated standard compositor remains the fallback.

Added synthetic `tests/test_live_bg_native.py` (ROM-free): verifies runtime tile content can change with fixed ROM geometry, live BG palette changes color, original flip orientation, foreground NORMAL/COVERED/SPLIT, invalid pointers and BG charbase/bit-depth guards. **153/153** full synthetic tests pass, zero skipped.

Verified with an isolated binary `local-build/bin/SmeraldoHD_World_STAGE.exe` and two independent mGBA 0.10.5 processes:
- Albanova frame 7300: `HD_LIVE_BG enabled=1 active=1`; 0 differences between live and static HD output in this frame, and 0 upper-HUD / relocated-dialogue mismatches against original stock.
- Albanova frame 7000: extra live NPC 1 / 218 pixels, stock GBA center 0 RGB differences.
- Home interior frame 10700: exact original 27,360 upper and 11,040 relocated dialogue pixels, live BG renderer active.
- Pokemon Center Cuordilava frame 1600: exact original 38,400 native pixels, live BG renderer active, 2 extra NPCs.
- All reports under ignored `local-output/`; ROM, screenshots and saves were never committed or uploaded.

**Not yet proven:** animated water or plant tiles at distinct live animation phases, mutable map tile IDs in EWRAM, environmental weather layers, BG color blending/window effects, or any despawned NPC. Do not call the experimental live BG path a complete faithful HD renderer.

Isolated QA tools accept `--hd-bin` to test a staging executable without overwriting another agent's running build. `local-output/build_hd_stage.sh` is an ignored local diagnostic, not a versioned production build script.

## Optional live background, still experimental

A separate opt-in path in research/native/live_background.h reads the actual current overworld BG VRAM (32 KiB) and BG palette RAM (256 colors), and repaints only the current map's original ROM-defined metatile positions. The runtime refuses unsupported BG register character bases or 8bpp mode. The opt-in switch SM_LIVE_BG=1 is NOT enabled by default in the normal launcher.

The source was compiled as an isolated local executable SmeraldoHD_World_LIVE_BG_QA.exe to avoid competing with the ordinary live build. With SM_LIVE_BG=1, independent stock/HD tests passed at Albanova frames 7000 and 7300 and Cuordilava Center frame 1600, including exact native center or relocated dialogue parity and unchanged extra NPC counts. Synthetic live-vram tile substitutions and BG1 NORMAL/SPLIT/COVERED semantics are tested. These results validate isolation and source selection in those scenes; they DO NOT yet prove every animated offscreen terrain pixel, weather, runtime metatile replacement or all 518 maps. Do not silently turn the experiment on for all scenes.

Convenience launcher for explicit VRAM trials: `Avvia_Smeraldo_HD_VRAM_Sperimentale.bat` sets `SM_LIVE_BG=1` only for the child game process and calls the existing isolated local HD launcher. This does not change the default behavior or overwrite the original user ROM and saves.
