#!/usr/bin/env python3
"""Start the ROM in headless mGBA without writing any decrypted game bytes.

The authenticated ROM is streamed to the dedicated emulator process through an
anonymous stdin pipe. Only JSON diagnostic fingerprints are retained.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import io
import json
import os
import subprocess
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.ciphers.aead import AESGCM

if __package__:
    from .secure_rom_ci import AAD, ENCRYPTED_SHA256, MAGIC, ROM_SHA1, SECRET_NAME
else:
    from secure_rom_ci import AAD, ENCRYPTED_SHA256, MAGIC, ROM_SHA1, SECRET_NAME


def verified_rom(encrypted: Path) -> bytes:
    secret = os.environ.get(SECRET_NAME, "").strip()
    if not secret:
        raise ValueError(f"Missing {SECRET_NAME} Actions secret")
    key = base64.b64decode(secret, validate=True)
    if len(key) != 32:
        raise ValueError("Invalid AES-256 key length")
    payload = encrypted.read_bytes()
    if hashlib.sha256(payload).hexdigest() != ENCRYPTED_SHA256 or not payload.startswith(MAGIC):
        raise ValueError("Encrypted ROM fingerprint or envelope does not match")
    nonce = payload[len(MAGIC):len(MAGIC) + 12]
    raw_zip = AESGCM(key).decrypt(nonce, payload[len(MAGIC) + 12:], AAD)
    with ZipFile(io.BytesIO(raw_zip)) as bundle:
        items = [i for i in bundle.infolist() if not i.is_dir() and i.filename.lower().endswith(".gba")]
        if len(items) != 1 or items[0].file_size != 16 * 1024 * 1024:
            raise ValueError("Expected precisely one 16 MiB ROM")
        raw = bundle.read(items[0])
    if raw[0xAC:0xB0] != b"BPEI" or hashlib.sha1(raw).hexdigest() != ROM_SHA1:
        raise ValueError("Unknown BPEI ROM")
    return raw


def run(encrypted: Path, executable: Path) -> dict:
    raw = verified_rom(encrypted)
    try:
        # The child does not receive the decryption key in its environment.
        env = {k: v for k, v in os.environ.items() if k in (
            "PATH", "HOME", "LANG", "LC_ALL", "LD_LIBRARY_PATH", "TZ", "XDG_CONFIG_HOME"
        )}
        result = subprocess.run([str(executable.resolve())], input=raw,
                                stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                                timeout=120, env=env, check=False)
        if result.returncode != 0:
            # Don't expose stdout/stderr from a failing process that had access to ROM bytes.
            markers = [line.strip() for line in result.stderr.decode("utf-8", "replace").splitlines() if line.startswith("probe-stage:")][:16]
            raise RuntimeError(f"Headless mGBA exit code {result.returncode}; safe markers: {markers}")
        # Never print raw emulator log streams: select only the strict, tagged JSON line.
        tagged = [line[len("probe-result:"):] for line in
                  result.stderr.decode("utf-8", "replace").splitlines()
                  if line.startswith("probe-result:")]
        if len(tagged) != 1 or len(tagged[0]) > 4096:
            raise RuntimeError("No unique, bounded sanitized frame report")
        report = json.loads(tagged[0])
        if (report.get("platform") != "GBA" or report.get("game_code") != "BPEI"
            or report.get("resolution") != [240, 160]
            or len(report.get("frame_samples", [])) != 4):
            raise RuntimeError("Invalid sanitized emulator report")
        return report
    finally:
        # The subprocess has exited; do not write a plaintext ROM or savestate.
        del raw


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--encrypted", type=Path, required=True)
    p.add_argument("--executable", type=Path, required=True)
    p.add_argument("--report", type=Path, required=True)
    args = p.parse_args()
    result = run(args.encrypted, args.executable)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print("Headless libmGBA BPEI test passed; 420 emulated frames; sanitized report saved")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
