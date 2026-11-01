# Research tools

## Current source files

| File | Purpose |
| --- | --- |
| `rom_audit.py` | Read-only inspection of the Italian Emerald BPEI ROM, map groups, map types, connection graph and cycle discrepancies |
| `validate_catalog.py` | Validate committed map metadata without a ROM |
| `native/emerald_map.c` / `.h` | C static metatile renderer: draws one layout into a caller-provided RGBA8888 buffer; no sprite/OAM/animation support |

## Run the ROM audit locally

Python 3.12+; no third-party dependency required.

```bash
python research/rom_audit.py --rom "/private/path/Pokemon - Versione Smeraldo (Italy).gba" --output local-output
```

ZIP with exactly one `.gba` also works. Results are `map_inventory.csv` and `map_report.json` in the output directory.

**Important:** The default map group pointer `0x4832BC` is specific to the verified BPEI SHA-1 `1692db322400c3141c5de2db38469913ceb1f4d4`. The audit refuses an unrecognized ROM with default offsets. Fixture tests may override `--group-table` and `--groups`.

The ROM is read-only and never copied into the repository.

## Test and compile

```bash
python -m unittest discover -s tests -v
python research/validate_catalog.py
mkdir -p build
gcc -std=c11 -Wall -Wextra -Werror -Iresearch/native research/native/emerald_map.c tests/test_native_invalid.c -o build/test_native
./build/test_native
```

CI executes these with synthetic GBA data; actual BPEI ROM testing is done locally and is **not** executed by GitHub Actions.

## C interface

- `emerald_map_render`: accepts a ROM memory buffer, layout offset, viewport center/size and a caller-owned RGBA8888 frame buffer; returns 0 on successful static render, negative on error.
- `emerald_map_layout_for_group`: resolves a map group+number using a caller-provided group pointer table offset.

The C code is from the earlier tested prototype and is licensed under MPL-2.0 as marked in source; no graphic assets, BIOS, commercial binaries or saves are included.

## Remaining work

- Reconcile the original Python graphics decoder and native C renderer with known local test vectors; prefer tests that compare all pixels.
- Integrate the rendering code with a forked mGBA. This does not yet happen.
- Add camera state, layered compositing, entity sprites, dynamic map state, connected layouts, and proper user-facing display scaling.

See [connection audit](../docs/CONNECTION_AUDIT.md), [runtime roadmap](../docs/ROADMAP.md), and [research import manifest](IMPORT_MANIFEST.md).
