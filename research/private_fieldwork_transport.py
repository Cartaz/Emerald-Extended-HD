#!/usr/bin/env python3
"""Confidential Flash128 save transport into private BPEI Actions jobs.

Receiver private key stays AES-GCM encrypted by existing repository secret.
Never print, commit, or artifact-export ROM, save plaintext, or secret keys.
"""
from __future__ import annotations
import argparse
import base64
import os
from pathlib import Path
import zlib

from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey, X25519PublicKey
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.kdf.hkdf import HKDF

AAD=b"Emerald-HD-private-fieldwork-v1"
ROOT=Path("fieldwork-inbox/secure-session")
KEYNAME="EMERALD_ROM_AES256_KEY_B64"

def b64(data:bytes)->str:
    return base64.b64encode(data).decode("ascii")
def un64(value:str)->bytes:
    return base64.b64decode(value.strip(),validate=True)
def secret()->bytes:
    key=un64(os.environ.get(KEYNAME,""))
    if len(key)!=32: raise ValueError("Missing/invalid GitHub Actions secret")
    return key
def derive(shared:bytes)->bytes:
    return HKDF(algorithm=hashes.SHA256(),length=32,salt=None,info=AAD).derive(shared)
def receiver():
    ROOT.mkdir(parents=True,exist_ok=True)
    priv=X25519PrivateKey.generate()
    raw=priv.private_bytes(serialization.Encoding.Raw,serialization.PrivateFormat.Raw,serialization.NoEncryption())
    pub=priv.public_key().public_bytes(serialization.Encoding.Raw,serialization.PublicFormat.Raw)
    nonce=os.urandom(12)
    (ROOT/"receiver_public.b64").write_text(b64(pub)+"\n")
    (ROOT/"receiver_private.enc.b64").write_text(b64(nonce+AESGCM(secret()).encrypt(nonce,raw,AAD+b":key"))+"\n")
    print("Receiver initialized: public key and authenticated encrypted private key only")
def encrypt_save(pub_path:Path,save_path:Path,output:Path):
    data=save_path.read_bytes()
    if len(data)!=131072: raise ValueError("Flash128 save length invalid")
    ephemeral=X25519PrivateKey.generate()
    theirs=X25519PublicKey.from_public_bytes(un64(pub_path.read_text()))
    key=derive(ephemeral.exchange(theirs))
    nonce=os.urandom(12)
    sender=ephemeral.public_key().public_bytes(serialization.Encoding.Raw,serialization.PublicFormat.Raw)
    packed=sender+nonce+AESGCM(key).encrypt(nonce,zlib.compress(data,9),AAD+b":save")
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(b64(packed)+"\n")
    print("AES-GCM sealed compressed save; plaintext never stored in GitHub")
def decrypt_save(output:Path, *, sealed_path:Path|None=None):
    wrap=un64((ROOT/"receiver_private.enc.b64").read_text())
    raw=AESGCM(secret()).decrypt(wrap[:12],wrap[12:],AAD+b":key")
    private=X25519PrivateKey.from_private_bytes(raw)
    packed=un64((sealed_path or (ROOT/"transported_save.enc.b64")).read_text())
    sender,nonce,ct=packed[:32],packed[32:44],packed[44:]
    key=derive(private.exchange(X25519PublicKey.from_public_bytes(sender)))
    save=zlib.decompress(AESGCM(key).decrypt(nonce,ct,AAD+b":save"))
    if len(save)!=131072:raise ValueError("Unexpected decrypted save length")
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_bytes(save)
    output.chmod(0o600)
    print("Authenticated private Flash128 save loaded in runner temporary directory")
def main():
    a=argparse.ArgumentParser()
    a.add_argument("command",choices=("receiver","seal","unseal"))
    a.add_argument("--public",type=Path)
    a.add_argument("--save",type=Path)
    a.add_argument("--output",type=Path)
    args=a.parse_args()
    if args.command=="receiver":receiver()
    elif args.command=="seal":encrypt_save(args.public,args.save,args.output)
    elif args.command=="unseal":decrypt_save(args.output)
if __name__=="__main__":
    main()
