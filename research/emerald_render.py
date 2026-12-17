#!/usr/bin/env python3
"""Read-only static BPEI map renderer; no Nintendo artwork or ROM is embedded.

Produces RGBA8888 in the same pixel format as the C test renderer.
No sprites, runtime animation, connections, or game-state effects are included.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
import zlib
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import HD_W,HD_H,GBA_W,GBA_H

from rom_audit import ITALIAN_SHA1, ROM, load_rom, read_maps


@dataclass(frozen=True)
class Layout:
    offset: int
    width: int
    height: int
    border: int
    blocks: int
    primary: int
    secondary: int


@dataclass(frozen=True)
class Tileset:
    graphics: bytes
    palettes_offset: int
    metatiles_offset: int


class EmeraldRenderer:
    def __init__(self, data: bytes, *, require_known_rom: bool = True):
        self.rom = ROM(data)
        self.data = data
        if require_known_rom and hashlib.sha1(data).hexdigest() != ITALIAN_SHA1:
            raise ValueError('ROM SHA-1 differs from the verified Italian BPEI dump')
        self._map_offsets: dict[tuple[int, int], int] | None = None

    def maps(self) -> dict[tuple[int, int], int]:
        if self._map_offsets is None:
            self._map_offsets = {
                (m['group'], m['number']): m['layout']
                for m in read_maps(self.rom)
            }
        return self._map_offsets

    def layout_for(self, group: int, number: int) -> Layout:
        return self.layout(self.maps()[(group, number)])

    def layout(self, offset: int) -> Layout:
        r = self.rom
        width, height = r.u32(offset), r.u32(offset+4)
        if not (1 <= width <= 160 and 1 <= height <= 160):
            raise ValueError('Invalid map dimensions')
        border = r.ptr(offset+8, align=2)
        blocks = r.ptr(offset+12, align=2)
        primary = r.ptr(offset+16)
        secondary = r.ptr(offset+20)
        if blocks + 2*width*height > len(self.data) or border + 8 > len(self.data):
            raise ValueError('Map blocks or border outside ROM')
        return Layout(offset, width, height, border, blocks, primary, secondary)

    @lru_cache(maxsize=64)
    def _lz77(self, offset: int) -> bytes:
        data = self.data
        if offset+4 > len(data) or data[offset] != 0x10:
            raise ValueError('Invalid LZ77 header')
        size = int.from_bytes(data[offset+1:offset+4], 'little')
        if not 0 < size <= 16*1024*1024:
            raise ValueError('Invalid LZ77 size')
        result = bytearray()
        i = offset + 4
        while len(result) < size:
            if i >= len(data): raise ValueError('Truncated LZ77 flags')
            flags = data[i]; i += 1
            for bit in range(7, -1, -1):
                if len(result) == size: break
                if flags & (1 << bit):
                    if i+2 > len(data): raise ValueError('Truncated LZ77 backreference')
                    first, second = data[i], data[i+1]; i += 2
                    n = (first >> 4) + 3
                    distance = (((first & 15) << 8) | second) + 1
                    if distance > len(result): raise ValueError('Invalid LZ77 backreference')
                    for _ in range(min(n, size-len(result))):
                        result.append(result[-distance])
                else:
                    if i >= len(data): raise ValueError('Truncated LZ77 literal')
                    result.append(data[i]); i += 1
        return bytes(result)

    @lru_cache(maxsize=64)
    def _tileset(self, offset: int) -> Tileset:
        r = self.rom
        if offset+24 > len(self.data) or self.data[offset] not in (0,1):
            raise ValueError('Invalid tileset header')
        graphic = r.ptr(offset+4)
        pal = r.ptr(offset+8,align=2)
        meta = r.ptr(offset+12,align=2)
        if self.data[offset]:
            tiles = self._lz77(graphic)
        else:
            tiles = self.data[graphic:graphic+512*32]
        return Tileset(tiles,pal,meta)

    @staticmethod
    def _rgb555(color: int) -> bytes:
        return bytes((((color >> shift & 31) << 3) | ((color >> shift & 31) >> 2)) for shift in (0,5,10))

    def _palettes(self, a: Tileset, b: Tileset) -> tuple[tuple[bytes, ...], ...]:
        out = []
        for p in range(16):
            base = (a if p<6 else b).palettes_offset + p*32
            if base+32 > len(self.data): raise ValueError('Palette outside ROM')
            out.append(tuple(self._rgb555(struct.unpack_from('<H',self.data,base+2*i)[0]) for i in range(16)))
        return tuple(out)

    def render(self, layout: Layout, *, width: int = HD_W, height: int = HD_H,
               center_x: int | None = None, center_y: int | None = None,
               border: str = 'black', border_radius_metatiles: int = 7) -> bytes:
        """Return a tightly packed RGBA framebuffer (alpha 255 everywhere).

        border='black' is byte-comparable with the existing C renderer.
        border='rom' repeats MapLayout's 2x2 pattern only within the original
        MAP_OFFSET band of 7 metatiles, not an infinite tiled landscape.
        Gameplay parity still requires validation against runtime mGBA.
        """
        if not (0 < width <= 4096 and 0 < height <= 4096):
            raise ValueError('Invalid framebuffer dimensions')
        if border not in ('black', 'rom'):
            raise ValueError('border must be black or rom')
        if not isinstance(border_radius_metatiles, int) or not 0 <= border_radius_metatiles <= 7:
            raise ValueError('border radius must be 0..7 metatiles')
        if center_x is None: center_x=layout.width*8
        if center_y is None: center_y=layout.height*8
        a,b=self._tileset(layout.primary),self._tileset(layout.secondary)
        pal=self._palettes(a,b)
        background=pal[0][0]
        origin_x=center_x-width//2
        origin_y=center_y-height//2
        framebuffer=bytearray(b'\x00\x00\x00\xff'*(width*height))

        @lru_cache(maxsize=1024)
        def patch(mid: int) -> bytes:
            tileset=a if mid<512 else b
            mi=mid if mid<512 else mid-512
            offset=tileset.metatiles_offset+mi*16
            if offset+16>len(self.data):
                raise ValueError('Metatile outside ROM')
            entries=struct.unpack_from('<8H',self.data,offset)
            pixels=bytearray((background+b'\xff')*256)
            for layer in range(2):
                for quad in range(4):
                    entry=entries[4*layer+quad]
                    tid=entry & 1023
                    source=(a if tid<512 else b).graphics
                    tid=tid if tid<512 else tid-512
                    if (tid+1)*32>len(source):
                        continue
                    palette=pal[(entry>>12)&15]
                    flipped_x=bool(entry & 0x400)
                    flipped_y=bool(entry & 0x800)
                    tile=source[tid*32:tid*32+32]
                    for y in range(8):
                        sy=7-y if flipped_y else y
                        for x in range(8):
                            sx=7-x if flipped_x else x
                            v=tile[sy*4+sx//2]
                            ci=(v>>4) if (sx&1) else (v&15)
                            if ci:
                                px=quad%2*8+x
                                py=quad//2*8+y
                                pixels[(py*16+px)*4:(py*16+px)*4+3]=palette[ci]
            return bytes(pixels)

        border_entries=struct.unpack_from('<4H',self.data,layout.border)
        left=origin_x//16
        top=origin_y//16
        right=(origin_x+width-1)//16
        bottom=(origin_y+height-1)//16
        for my in range(top,bottom+1):
            for mx in range(left,right+1):
                inside=0 <= mx < layout.width and 0 <= my < layout.height
                if not inside and (border=='black' or
                                   mx < -border_radius_metatiles or my < -border_radius_metatiles or
                                   mx >= layout.width+border_radius_metatiles or
                                   my >= layout.height+border_radius_metatiles): continue
                if inside:
                    mid=self.rom.u16(layout.blocks+2*(my*layout.width+mx))&1023
                else:
                    # Original game uses a 2x2 patterned border grid. The
                    # precise phase is subject to in-game camera validation.
                    mid=border_entries[(mx&1)+2*(my&1)]&1023
                source=patch(mid)
                x0,y0=mx*16-origin_x,my*16-origin_y
                xlo,ylo=max(0,-x0),max(0,-y0)
                xhi,yhi=min(16,width-x0),min(16,height-y0)
                if xlo>=xhi or ylo>=yhi: continue
                for sy in range(ylo,yhi):
                    src=(sy*16+xlo)*4
                    dst=((y0+sy)*width+x0+xlo)*4
                    n=(xhi-xlo)*4
                    framebuffer[dst:dst+n]=source[src:src+n]
        return bytes(framebuffer)


def save_png_rgba(path: Path, width: int, height: int, pixels: bytes) -> None:
    """Write PNG losslessly using Python stdlib; avoids runtime Pillow dependency."""
    if len(pixels)!=width*height*4:
        raise ValueError('RGBA buffer size mismatch')
    def chunk(tag: bytes, payload: bytes) -> bytes:
        return struct.pack('>I',len(payload))+tag+payload+struct.pack('>I',zlib.crc32(tag+payload)&0xffffffff)
    raw=bytearray()
    for y in range(height):
        raw.append(0)
        raw.extend(pixels[y*width*4:(y+1)*width*4])
    png=(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,6,0,0,0))
         +chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(png)


def main(argv=None) -> int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--rom',type=Path,required=True)
    p.add_argument('--group',type=int,required=True)
    p.add_argument('--map',type=int,required=True,dest='map_number')
    p.add_argument('--width',type=int,choices=(GBA_W,HD_W),default=HD_W)
    p.add_argument('--height',type=int,choices=(GBA_H,HD_H),default=HD_H)
    p.add_argument('--center-x',type=int)
    p.add_argument('--center-y',type=int)
    p.add_argument('--border',choices=('black','rom'),default='black')
    p.add_argument('--border-radius',type=int,default=7,help='ROM border width in metatiles, 0..7')
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args(argv)
    renderer=EmeraldRenderer(load_rom(args.rom))
    lay=renderer.layout_for(args.group,args.map_number)
    pixels=renderer.render(lay,width=args.width,height=args.height,center_x=args.center_x,
                           center_y=args.center_y,border=args.border,
                           border_radius_metatiles=args.border_radius)
    save_png_rgba(args.output,args.width,args.height,pixels)
    print(f'Saved {args.output} ({args.width}x{args.height}) from BPEI map {args.group}:{args.map_number}; static ROM data only')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
