# Original-first baseline: 2×2 borders and real map connections

**Reference inspection (before implementation): 2026-11-01**

## Source of truth

- Original reverse-engineered gameplay: [pret/pokeemerald `src/fieldmap.c`](https://github.com/pret/pokeemerald/blob/master/src/fieldmap.c)
- ROM-specific evidence: BPEI `MapLayout.border`, `MapHeader.connections`, `MapLayout.map` data. Treat the English decompilation as behavioral specification, **not** as a source for hard-coded BPEI RAM offsets.
- Runtime baseline: previously verified 240×160 native mGBA capture / 960×640 center at Albanova, frame 7000. This does **not** verify edge cases or every surrounding tile.

## Behavior verified by reading the original source

1. `InitMapLayoutData` initializes **one active** `gBackupMapLayout` to `MAPGRID_UNDEFINED`, copies its own tile layout and then calls `InitBackupMapLayoutConnections`.
2. The connection routine processes **only the active MapHeader's direct connections**, in listed order. `FillNorth/SouthConnection` copies at most `MAP_OFFSET=7` rows. `FillWestConnection` copies 7 columns. `FillEastConnection` copies `MAP_OFFSET+1` (8) columns.
3. Metatiles not defined in the active backup grid fall back to **the active map's** 2×2 border (`MapGridGetMetatileIdAt` → `GetBorderBlockAt`); no other map's border is used.
4. The backup grid uses `MAP_OFFSET` on all sides; the actual active/connection metatiles are in an offset buffer. Local parity for border ID is `(map_x & 1) + 2*(map_y & 1)`, after accounting for `MAP_OFFSET=7`.
5. The current map's tilesets/palettes are the active renderer resources; connection strips provide *metatile IDs* which are interpreted using this context. Rendering an adjacent map with its own tileset/palette can be wrong, even if its raw layout is valid.

## Defect exposed by the user's screenshots

The old `emerald_world_draw` rendered **all connected layouts plus a 7-metatile ring for each connected map**, recursively traversing the map graph. This can place unexpected rectangular water, trees or forest on the global Hoenn atlas. It is a useful diagnostic reconstruction, but **not** stock game's active-map buffering logic. The earlier 35,488 auto-border positions / 5,362 overlaps are diagnostic atlas counts, not a set of verified in-game pixels. Accordingly, prior claims of universal vanilla border fidelity must be retracted.

## Before-change acceptance criteria (ROM-free)

- In strict active-map mode, fill blank slots with **only the active MapLayout's own border**.
- Draw only **direct connection strips** (north/south/west 7, east 8 metatiles), never recursive second-hop map layouts, and never use other maps' border.
- When connection strips overlap, process in active MapHeader order, as in stock source.
- Draw connection metatiles using the **active** tilesets rather than a neighbor-specific palette.
- Keep original 240×160 mGBA video unchanged, with no changes to save state, collision, movement, scripts or ROM data.
- At pixels outside verified original buffering and outside static known ROM data, choose **unknown/black**, not arbitrary scenery.
- Preserve legacy global atlas as an explicitly labeled *diagnostic only* mode to study placement conflicts, not the default runtime output.
- Add synthetic fixtures that fail before the change and pass after. On BPEI and stock mGBA, compare like-for-like scenes at multiple borders before declaring runtime pixel parity.

## Fidelity uncertainty

A finite `MAP_OFFSET` ring in the 960×640 **expanded** output is a conservative compatibility choice, **not** the entire possible behavior of the original `MapGridGetMetatileIdAt` for arbitrary outside-grid coordinates. Beyond the stock camera's normal scope, no original 960×640 screenshot exists for comparison. Mark those pixels as `UNKNOWN_BLACK` until verified.

Do **not** report the next prototype as fully faithful merely because the new unit tests pass. Actual BPEI runtime border-frame comparisons remain a separate required gate.
