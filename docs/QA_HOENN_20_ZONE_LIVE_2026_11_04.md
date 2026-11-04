# QA live Hoenn 20-zone — 4 novembre 2026

## Provenienza e limite della certificazione

Repo privata: `Cartaz/Pokemon-emerald-extended-HD-research`. Workflow `Hoenn 20-zone private BPEI reconnaissance`.

- Run iniziale: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873194342 — **failure**, preflight/build/aggregator passed, 20/20 exploration failed with `ModuleNotFoundError` before runtime. All 20 old zone artifacts plus global summary were published; **0 visits, movements and screenshots**. Root cause: absolute import `from secure_rom_ci` in `research/secure_mgba_boot.py` when loaded as package; fixed separately on main in commit `553e44f7e36a0dbb4eade13acdc076736c6f412f`. Smoke preflight `11404f5a4c710f43cdd94200d5a5e769a12898de`; safe missing-module logging `28b31c89466f57edd8543c1f0bc44b3f7bff15f1`.
- Corrected run: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873953037 — **success** as a workflow, not as a complete fieldwork audit; commit `5e2bf6d12933ffbb51c1f413748a51a715c3c134`. **518 assigned / 2 with real movement / 271 actual movements / 76 perimeter pairs / 0 certified maps**, 20 zone artifacts plus one global and one ROM-free binary artifact.
- Global evidence (14-day retention): https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873953037/artifacts/13345747028

## Exact per-zone results

| Zone | IDs assigned | Run status | Maps visited with movement | Real movement records | Perimeter screenshot pairs | Stock sample |
|---|---:|---|---:|---:|---:|---|
| Z01 | 15 | IN_PROGRESS | 2 | 271 | 76 | PASS 12/12 campioni |
| Z02 | 12 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z03 | 27 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z04 | 29 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z05 | 31 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z06 | 27 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z07 | 21 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z08 | 22 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z09 | 17 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z10 | 20 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z11 | 30 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z12 | 26 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z13 | 25 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z14 | 20 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z15 | 19 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z16 | 27 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z17 | 31 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z18 | 37 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z19 | 35 | NO_CONFIRMED_MOVEMENT | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |
| Z20 | 47 | BLOCKED_START_OR_NO_ACCESS | 0 | 0 | 0 | UNAVAILABLE_NO_FRAME_SAMPLES |

Each zone has its **separate** report under `docs/fieldwork-results/Zxx/run-41873953037.md` with the matching original artifact link and blocker. All 20 source ZIPs were downloaded/audited as source evidence, no raw proprietary assets or secrets copied into this Git tree.

## Z01 evidence and limits

`0:9` (Albanova) has 260 step records / 153 unique positions / 69 screenshot pairs; `0:16` (Percorso 101) has 11 step records / 11 unique positions / 7 pairs. Original+HD images originate from the same emulator capture; audit checks PNG 240x160 vs HD 960x640 same-frame center crop pixel-perfect, SHA-256 vs trace, no missing pairs. Stock replay sampled 12/12 frames matching (**not** an exhaustive full original-game comparison). All reports remain `IN_PROGRESS` or blocked. Per-map source and images: https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41873953037/artifacts/13346611443

No completion of interiors, collision/warp topology, every physical frontier, original offscreen HD pixel policy, or whole-run stock parity is claimed. The path of 271 movements in two maps must not be treated as exhaustive coverage of 518 maps.

## Startup / access diagnosis

The old package import crash is verified fixed by live workflow success. For Z02–Z18 and Z20, the zone autonomous observer terminates `start_outside_zone_or_position_unverified` because the shared authenticated save's live state cannot be certified inside the assigned zone. There are no authentic `fieldwork-inbox/zone-seeds/Zxx/transported_save.enc.b64` seeds nor `research/replays/zones/Zxx.txt` replay files in the main tree: create them only through unmodified in-game movement and authorized sealing. A ROM-static mask is merely an access hint.

Z19 (`26:31`, Battle Factory Lobby) starts from shared save on that owned map, but records zero movement, 12 joypad attempts and 4 blocked directions. Menu/script lock, collisions or input-controller behavior remain **unverified**, so do not classify the area as genuinely impassable without stock input replay.

## Independent replay seed correction in this branch

The published runner (see `research/zone_fieldwork_runner.py`) previously passed the **mutable primary save path** to independent stock comparison only after the first world run. The emulator may persist a changed Flash128 save while running, undermining the claim that both runs started with identical initial state. This is a reproducibility risk in the *harness*, not a difference demonstrated in the original game. The minimal correction now snapshots the authenticated 131072-byte Flash128 save into a private temp `stock_initial.sav` at permission 0600, before the first emulator process. Stock comparison reads this independent snapshot, and neither save is committed, logged or uploaded. New ROM-free tests verify it remains identical to pre-run bytes despite mutations of live save, and rejects invalid length. 

**This change is NOT yet verified by a new live BPEI run** and does not retroactively upgrade the recorded 12/12 stock PASS to a certified result. No new paid live run should start during another active run. The code must go through PR QA first.

## Required next steps

1. Preserve the genuine Z01 result ZIP and hashes in the private evidence system before the temporary Actions artifact expires (3 days); never run the disabled historical unfiltered importer or overwrite old observations.
2. Obtain genuine per-zone start states by the game's native normal gameplay and seal only with authorized existing receiver/secret. Do not teleport, write ROM/RAM or forge game-state fields.
3. Perform one supervised original/stock replay on Z19 to diagnose the input lock. For Z01 progress from the authenticated replay toward next connected maps while preserving every real step.
4. Extend movement+blocked/warp observation to all **physically reachable** frontier recesses, dynamically gated interiors and water traversal, then verify per-map hashes, HD 240x160 crop, stock parity and only then mark `COMPLETE_VERIFIED`.

Sources: `AGENTS.md`, `docs/ROM_BOOTSTRAP_BPEI.md`, `docs/HOENN_20_JOB_COORDINATOR.md`, `docs/fieldwork-zones/PROTOCOLLO.md`, canonical manifest and original GitHub Actions artifact links above.
