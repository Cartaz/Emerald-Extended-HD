# Independent audit — Z01 authenticated run 41941527945 (2026-11-05)

Source: [GitHub Actions run](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/actions/runs/41941527945), immutable artifact ID `13377145504` (`hoenn-zone-Z01`). This report is an audit of a pre-existing run, **not** a new movement session and **not** map certification. Original BPEI SHA-1: `1692db322400c3141c5de2db38469913ceb1f4d4`. No ROM, save or key included.

## Independently checked artifact bytes

- Opened the ZIP directly; found 84 unique `maps/*/originale/step_*.png` and 84 matching `maps/*/hd/step_*.png`, with **zero missing counterpart pairs**.
- Decoded every image to RGBA using Pillow and compared every pixel of the HD rectangle `(360,240,600,400)` to the 240×160 original. **84/84 exact matches**, zero failures. All originals are 240×160; all HD captures 960×640.
- SHA-256 of each original image: **84 distinct hashes**. Distribution: `0:9` Albanova **69 pairs**, `0:16` Route 101 **15 pairs**. This checks image distinctness, **not** whether coordinates are unique or all boundaries are covered.
- `result.json`: 313 actual movements; two observed map IDs; 1 authenticated cardinal connection (`0:9 -> 0:16`), 0 verified warp events; 1 transition pending; 1 unowned/untrusted position; `controller_termination=frontier_exhausted_or_unreachable`. Stock replay reports **12/12 sampled frames matching** in a separate mGBA process; this audit did not independently replay the ROM and does not upgrade that sample to complete parity.

## Reproducible blocker, no inferred destination

At frame 27642 the controller records `LINK_TRANSITION_PENDING` at Albanova `0:9 (11,0)`; frame 27643 confirms Route 101 `0:16 (11,19)` and `LINK_VERIFIED`. Frame 28482 exposes `0:0 (0,0)` for one sample, then frame 28483 resumes Route 101 `0:16 (3,17)`; frame 28705 terminates. The transient **does not prove** an actual visit to Petalburg City (`0:0`), a warp or a third map. The controller intentionally fails closed when an unowned/untrusted sample is observed; exact original-state diagnosis remains open in [issue #24](https://github.com/Cartaz/Pokemon-emerald-extended-HD-research/issues/24).

## Coverage classification

- `0:9`: **IN_PROGRESS**, not `COMPLETE_VERIFIED`.
- `0:16`: **IN_PROGRESS**, not `COMPLETE_VERIFIED`.
- Remaining 13 assigned Z01 map IDs: **BLOCKED_ACCESS / NOT_OBSERVED** in this run, not claimed visited.
- No original/HD pair is imported by this PR, avoiding duplication of previously preserved evidence; no checklist completion flag is changed.

## Next discriminating experiment

Instrument ROM-free C/Python tests for transient map-ID recovery and for the exhausted candidate frontier, logging why each static warp/link candidate is excluded (unreachable approach, failed joypad edge, already-entered destination, unowned destination). Then perform a **single** authenticated BPEI Z01 run only if a tested controller fix materially changes behavior. Independently audit its new PNG pairs and stock replay before importing evidence under a unique run-scoped namespace. Never turn ROM-static warp hypotheses into visited maps.
