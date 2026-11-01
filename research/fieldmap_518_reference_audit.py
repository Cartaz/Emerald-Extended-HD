#!/usr/bin/env python3
"""Original-first BPEI fieldmap semantics across ALL 518 MapHeaders.

Two independent, ROM-byte-only reconstructions:
 A: literal InitMapLayoutData + Fill{South,North,West,East}Connection
    in pret/pokeemerald/src/fieldmap.c (original backup grid).
 B: the limited active-map border / direct-connection geometry implemented
    by emerald_world_draw_active + emerald_map_render_active_backup_border.

Compares the 10-bit metatile IDs in all 518 backup grids; not rendered RGB
frames, mGBA gameplay or pixel-perfect proof. Strictly no ROM graphics output.
"""
from __future__ import annotations
from collections import Counter
import json, struct, hashlib
from pathlib import Path

EXPECTED_SHA1 = "1692db322400c3141c5de2db38469913ceb1f4d4"
BASE = 0x08000000
UNDEFINED = 1023

def run(raw: bytes) -> tuple[list[dict], dict]:
    if hashlib.sha1(raw).hexdigest() != EXPECTED_SHA1:
        raise ValueError("Expected the verified Italian BPEI ROM")
    u32 = lambda p: struct.unpack_from("<I", raw, p)[0]
    i32 = lambda p: struct.unpack_from("<i", raw, p)[0]
    u16 = lambda p: struct.unpack_from("<H", raw, p)[0]
    def ptr(p: int) -> int:
        out = u32(p) - BASE
        if not 0 <= out < len(raw) or out % 4:
            raise ValueError("Invalid ROM pointer")
        return out
    starts = [ptr(0x4832bc + 4*g) for g in range(34)]
    maps = {}
    for g, st in enumerate(starts):
        end = starts[g+1] if g < 33 else 0x4832bc
        if (end-st) % 4: raise ValueError("Map group table mismatch")
        for n in range((end-st)//4):
            header = ptr(st + 4*n)
            layout = ptr(header)
            w, h = u32(layout), u32(layout+4)
            data, border = ptr(layout+12),ptr(layout+8)
            if w < 1 or h < 1 or w > 160 or h > 160:
                raise ValueError("Out of bounds map")
            edges=[]
            if u32(header+12):
                head=ptr(header+12);entries=u32(head);at=ptr(head+4)
                for j in range(entries):
                    q=at+j*12;d=u32(q)
                    if d in (1,2,3,4):
                        edges.append((d,i32(q+4),(raw[q+8],raw[q+9])))
            maps[g,n] = dict(w=w,h=h,data=data,border=border,edges=edges,
                             type=raw[header+23],id=f"{g}:{n}")
    if len(maps) != 518: raise ValueError("Expected 518 maps")

    results=[]
    mismatch_total=0
    compared_total=0
    first_mismatch=None
    copy_out_of_bounds=0
    for (g,n),m in maps.items():
        w,h=m["w"],m["h"]
        bw,bh=w+15,h+14 # original MAP_OFFSET_W=15 / MAP_OFFSET_H=14
        # A: source-exact backup buffer, UNDEFINED where not initialized.
        backup=[UNDEFINED]*(bw*bh)
        for y in range(h):
            for x in range(w):
                backup[(y+7)*bw+x+7]=u16(m["data"]+2*(y*w+x))
        # B: active layout + own border with the asymmetric original envelope.
        border=[u16(m["border"]+2*i) for i in range(4)]
        model=[None]*(bw*bh)
        for y in range(bh):
            for x in range(bw):
                lx,ly=x-7,y-7
                if 0<=lx<w and 0<=ly<h:
                    model[y*bw+x]=u16(m["data"]+2*(ly*w+lx))
                else:
                    model[y*bw+x]=border[(lx&1)+2*(ly&1)]
        faulty=0
        for direction,offset,key in m["edges"]:
            target=maps.get(key)
            if target is None: raise ValueError(f"Unknown connection {g}:{n}->{key}")
            cw,ch=target["w"],target["h"]
            # A: original fieldmap.c Fill*Connection exact destination/source
            if direction == 1: # south
                dx=offset+7;dy=h+7;sx=sy=0
                if dx<0: sx=-dx;width=min(dx+cw,bw);dx=0
                else:width=min(cw,bw-dx)
                height=7
            elif direction == 2: # north
                dx=offset+7;dy=0;sy=ch-7;sx=0
                if dx<0:sx=-dx;width=min(dx+cw,bw);dx=0
                else:width=min(cw,bw-dx)
                height=7
            elif direction == 3: # west
                dx=0;dy=offset+7;sx=cw-7;sy=0
                if dy<0:sy=-dy;height=min(dy+ch,bh);dy=0
                else:height=min(ch,bh-dy)
                width=7
            else: # east
                dx=w+7;dy=offset+7;sx=sy=0
                if dy<0:sy=-dy;height=min(dy+ch,bh);dy=0
                else:height=min(ch,bh-dy)
                width=8
            if not (width>0 and height>0 and sx>=0 and sy>=0 and
                    sx+width<=cw and sy+height<=ch and dx>=0 and dy>=0 and
                    dx+width<=bw and dy+height<=bh):
                faulty+=1
                copy_out_of_bounds+=1
                continue
            for yy in range(height):
                for xx in range(width):
                    tile=u16(target["data"]+2*((sy+yy)*cw+sx+xx))
                    backup[(dy+yy)*bw+dx+xx]=tile
            # B: renderer's active-local direct rectangular strips, clipped.
            px,py=(offset,h) if direction==1 else \
                  (offset,-ch) if direction==2 else \
                  (-cw,offset) if direction==3 else (w,offset)
            x0,y0,x1,y1=px,py,px+cw,py+ch
            if direction==1:y0,y1=h,h+7
            elif direction==2:y0,y1=-7,0
            elif direction==3:x0,x1=-7,0
            else:x0,x1=w,w+8
            x0=max(x0,px,-7);y0=max(y0,py,-7)
            x1=min(x1,px+cw,w+8);y1=min(y1,py+ch,h+7)
            for ly in range(y0,y1):
                for lx in range(x0,x1):
                    if not (0<=lx+7<bw and 0<=ly+7<bh and
                            0<=lx-px<cw and 0<=ly-py<ch):
                        continue
                    model[(ly+7)*bw+lx+7]=u16(target["data"]+
                        2*((ly-py)*cw+lx-px))
        mismatches=0
        for y in range(bh):
            for x in range(bw):
                original=backup[y*bw+x]
                if original==UNDEFINED:
                    original=border[((x-7)&1)+2*((y-7)&1)]
                if (original & 1023) != (model[y*bw+x] & 1023):
                    mismatches+=1
                    if first_mismatch is None:
                        first_mismatch=dict(group=g,number=n,x=x-7,y=y-7,
                                            reference_id=original&1023,
                                            renderer_id=model[y*bw+x]&1023)
        mismatch_total+=mismatches
        compared_total+=bw*bh
        results.append(dict(group=g,number=n,map_type=m["type"],width=w,height=h,
                            connection_count=len(m["edges"]),tested_metatiles=bw*bh,
                            mismatches=mismatches,connection_range_errors=faulty,
                            stock_mgba_in_game_verified=False))
    output=dict(
        baseline="pret/pokeemerald/src/fieldmap.c; independent original backup-grid model",
        comparison="10-bit ROM metatile IDs, NOT runtime pixels, dynamic game state or reachable camera",
        maps=len(results),connections=sum(x["connection_count"] for x in results),
        compared_metatiles=compared_total,metatile_mismatches=mismatch_total,
        maps_with_mismatches=sum(x["mismatches"]>0 for x in results),
        invalid_connection_copy_regions=copy_out_of_bounds,
        first_mismatch=first_mismatch,
        game_code="BPEI",
        use_for_runtime_fidelity_claim=False,
    )
    if output["connections"]!=134 or mismatch_total or copy_out_of_bounds:
        raise RuntimeError(f"Source-semantic regression: {output}")
    return results,output

def main():
    import argparse, zipfile
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--rom",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    args=p.parse_args()
    if args.rom.suffix.lower()==".zip":
        with zipfile.ZipFile(args.rom) as z:
            files=[f for f in z.namelist() if f.lower().endswith(".gba")]
            if len(files)!=1:raise ValueError("Expected one BPEI GBA ROM")
            raw=z.read(files[0])
    else:raw=args.rom.read_bytes()
    maps,summary=run(raw)
    args.out.mkdir(parents=True,exist_ok=True)
    (args.out/"fieldmap_reference_summary.json").write_text(
        json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    (args.out/"fieldmap_reference_518_maps.json").write_text(
        json.dumps(maps,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps(summary,indent=2,ensure_ascii=False))
if __name__=="__main__":main()
