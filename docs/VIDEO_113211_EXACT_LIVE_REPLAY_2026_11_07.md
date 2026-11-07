# Video QA — exact live session replay (2026-11-07, 11:32:11)

## Evidence and scope

- Private user screen recording: 8.384 seconds, 1430×956 at 30 FPS; reviewed visually, not copied to Git.
- Original live runtime log and **119 actual GBA input-mask transitions** captured by the launcher. Private evidence is preserved only in ignored `local-output/evidence-113211/live-session.log`, `replay.txt`, and the resulting `stock-parity-*.json` reports.
- Original ROM: verified Italian BPEI, loaded read-only by mGBA; original research Flash128 save loaded into temporary emulated storage. No cheat, RAM patch or file mutation. All test executions are independent fresh emulated runs.
- There were **zero F1 toggles** in the live log. User input did **not** disable HD.

## Original-engine reproduction

Replayed all 119 recorded game-input changes from reset to **frame 4762** with the original ROM and same Flash128. A replayed diagnostic trace, cross-compared to the original live log, matched **26/26 event markers exactly**, including all map changes, view-state changes, prolonged registration failures and the final emulation frame.

Key original events around the 8.384 s clip:

| Frame | Authentic event | HD presentation |
|---|---|---|
| 3434 | Graphic registration temporarily lost approaching the door of Centro Pokémon | Fail-closed, native GBA screen; the game begins its original fade |
| 3480 | Original MapHeader switches to internal **4:5** | The 14×9-metatile indoor layout is loaded; camera validation still in progress |
| 3493 | 60 frames with no verified registration | Diagnostic only, no change to game state |
| 3528 | Camera registered in map 4:5 again | Full genuine room decoded |
| 3720 | Original MapHeader switches back to exterior **0:12** | Brief fail-closed interval, original native screen |
| 3738 | Camera registered again in Cuordilava | Connected outdoor HD terrain restored |

At frame 3540, the real **Centro Pokémon indoor ROM MapLayout is 14×9 metatiles = 224×144 pixels**. The visually small colorful room in the user's video spans the whole authentic room footprint, scaled by the display. Surrounding black is intentional; creating more rooms or extending a floor without ROM data would violate the fidelity requirement. Note that **`extended=1` does not imply that all 960×640 pixels contain authored map data**; room dimensions are finite.

The observed 3434→3528 interval is **94 emulated frames**, not a claim of 94 continuous on-screen black frames. It covers the original entry transition and the beginning of new-map camera registration.

## Stock-versus-HD pixel proof for the actual recorded inputs

The independent mGBA stock `mgba_local_scout.exe` and standard HD core replayed the same exact original 119-input sequence and private research seed. Results:

| Frame | Original map | HD registered | Original 240×160 center RGB discrepancies | HD offscreen nonblack |
|---|---|---|---:|---:|
| 3450 | Exterior 0:12 | No (fade) | **0/38,400** | 0 |
| 3540 | Indoor 4:5 | Yes (real 14×9 room) | **0/38,400** | 12,299 |
| 3750 | Exterior 0:12 | Yes | **0/38,400** | 374,926 |

No unsupported UI repositioning was used in these comparisons (`--classic-ui`), so native center pixel identity is unambiguous.

This conclusively reproduces **the recorded original transition events** and their conservative presentation behavior. The exact RGB of the compressed MP4 was not independently compared pixel-by-pixel against a raw capture, nor were all possible warps certified.

## Outcome

**No rendering defect in this clip requiring a new terrain patch.** A large black area while inside is the correct representation of the finite original 14×9 room. A brief native-only screen during a fade/warp is the renderer's explicit fail-closed behavior, not an F1 toggle. Do not replace that black area with generated/imagined tiles. Potential unrelated black outdoor perimeter gaps, weather, sprite unloading, map cycles and all-map fieldwork remain separately unverified.

For later analysis, preserve `local-output/last-live-session.log` and `last-live-inputs.txt` before the next launcher invocation; opening the launcher overwrites them. The evidence for this video is already copied to `local-output/evidence-113211/`.

## Authorities

- Original private Italian BPEI ROM MapHeader/MapLayout bytes (read-only, not redistributed).
- Original game: https://github.com/pret/pokeemerald/blob/master/src/overworld.c
- Original camera: https://github.com/pret/pokeemerald/blob/master/src/field_camera.c
- Original map rendering: https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c
- Earlier session-specific research: `docs/VIDEO_104332_UI_AND_ROUTE_112_2026_11_07.md`
