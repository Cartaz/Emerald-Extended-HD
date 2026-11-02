#!/usr/bin/env python3
"""Verify an encrypted private BPEI ZIP in RAM. Never persist game data to disk."""
from __future__ import annotations
import argparse
import base64
import hashlib
import io
import json
import os
import sys
from pathlib import Path
from zipfile import ZipFile
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

MAGIC = b'EMERALDHD1'
AAD = b'Cartaz/Pokemon-emerald-extended-HD-research|BPEI|v1'
ROM_SHA1 = '1692db322400c3141c5de2db38469913ceb1f4d4'
ENCRYPTED_SHA256 = '3426475c21fe77635344800bab78db8794ece6984e7073b6eb13e96a26f5eee9'
SECRET_NAME = 'EMERALD_ROM_AES256_KEY_B64'


def audit(encrypted: Path) -> dict:
    secret = os.environ.get(SECRET_NAME, '').strip()
    if not secret:
        raise ValueError('Missing private Actions secret')
    key = base64.b64decode(secret, validate=True)
    if len(key) != 32:
        raise ValueError('Invalid key length')
    payload = encrypted.read_bytes()
    if not (len(MAGIC) + 28 <= len(payload) < 32 * 1024 * 1024):
        raise ValueError('Invalid encrypted payload size')
    if hashlib.sha256(payload).hexdigest() != ENCRYPTED_SHA256:
        raise ValueError('Unexpected encrypted payload hash')
    if not payload.startswith(MAGIC):
        raise ValueError('Unsupported encrypted envelope')
    nonce = payload[len(MAGIC):len(MAGIC) + 12]
    zipped = AESGCM(key).decrypt(nonce, payload[len(MAGIC) + 12:], AAD)
    with ZipFile(io.BytesIO(zipped)) as archive:
        matches = [x for x in archive.infolist()
                   if not x.is_dir() and x.filename.lower().endswith('.gba')]
        if len(matches) != 1 or matches[0].file_size != 16 * 1024 * 1024:
            raise ValueError('Invalid ROM ZIP structure')
        raw = archive.read(matches[0])
    if raw[0xAC:0xB0] != b'BPEI' or hashlib.sha1(raw).hexdigest() != ROM_SHA1:
        raise ValueError('Unknown Italian ROM')
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from rom_audit import ROM, read_maps, read_connections, audit_graph
    from emerald_render import EmeraldRenderer
    memory = ROM(raw)
    maps = read_maps(memory)
    invalid = read_connections(memory, maps)
    graph = audit_graph(maps)
    renderer = EmeraldRenderer(raw)
    samples = []
    for width, height in [(240, 160), (480, 320), (960, 640)]:
        layout = renderer.layout_for(0, 0)
        rgba = renderer.render(layout, width=width, height=height)
        samples.append({'viewport': [width, height], 'rgba_sha256': hashlib.sha256(rgba).hexdigest()})
    count = sum(len(x['connections']) for x in maps)
    if len(maps) != 518 or count != 134 or invalid:
        raise ValueError('Map regression detected')
    # Pure geometry, authenticated BPEI bytes stay in RAM. Do not export tile
    # graphics or player saves in the metadata report.
    from hoenn_4x_sweep import sweep as geometric_sweep
    _, coverage = geometric_sweep(memory)
    main = coverage['main_geographic_component']
    if not (coverage['total_maps'] == 518
            and coverage['camera_centers_checked'] == 315712
            and main['maps'] == 49
            and main['layout_metatiles'] == 122580
            and main['rom_border_metatiles'] == 41818
            and main['unresolved_metatiles'] == 89462):
        raise ValueError('Hoenn 4x geometric coverage regression')
    from fieldmap_518_reference_audit import run as reference_fieldmap_sweep
    _, fieldmap_check = reference_fieldmap_sweep(raw)
    # Read-only original ROM collision bitfields for previously unobserved
    # Albanova tiles. This is STATIC_ONLY, never a traversability claim.
    from bpei_albanova_collision import analyze as analyze_frontier
    frontier_path = (Path(__file__).resolve().parents[1] /
                     "osservazioni sul campo/albanova/frontiera_coordinate_2026_11_02.json")
    frontier = json.loads(frontier_path.read_text(encoding="utf-8"))
    collision_report = analyze_frontier(raw, frontier)
    if collision_report["map_count"] != 6 or collision_report["candidate_count"] != 261:
        raise ValueError("Albanova frontier input mismatch")
    return {
        'albanova_static_collision_frontier': collision_report,
        'original_fieldmap_comparison': fieldmap_check,
        'rom_code': 'BPEI', 'rom_sha1': ROM_SHA1,
        'map_count': len(maps), 'connection_count': count,
        'component_sizes': graph['components'],
        'cycle_discrepancies': len(graph['cycle_discrepancies']),
        'static_render_samples': samples,
        'hoenn_4x_coverage': coverage,
        'note': 'ROM data audited in memory; NOT a runtime mGBA test',
    }


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--encrypted', type=Path, required=True)
    p.add_argument('--report', type=Path, required=True)
    args = p.parse_args()
    report = audit(args.encrypted)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Authenticated BPEI audit passed; maps={report["map_count"]}, '
          f'connections={report["connection_count"]}; sanitized report saved')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
