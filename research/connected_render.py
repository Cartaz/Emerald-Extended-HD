#!/usr/bin/env python3
"""ROM-only multi-layout viewport anchored to the CURRENT map (not a global atlas).

This is an offline preview, NOT a live mGBA renderer. It does not render NPCs,
animations, overworld effects, collision, or dynamic map changes.
"""
from __future__ import annotations

import argparse
from collections import deque
from dataclasses import asdict, dataclass
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from research.viewport import HD_W,HD_H

from emerald_render import EmeraldRenderer, save_png_rgba
from rom_audit import connection_delta, load_rom, read_connections, read_maps


@dataclass(frozen=True)
class Placement:
    group: int
    number: int
    x: int  # relative to the active map's top-left, in pixels
    y: int
    depth: int


class ConnectedRenderer:
    def __init__(self, renderer: EmeraldRenderer, *, maps: list[dict] | None = None):
        self.renderer=renderer
        if maps is None:
            maps=read_maps(renderer.rom)
            invalid=read_connections(renderer.rom,maps)
            if invalid:
                raise ValueError(f'Unresolved ROM map connections: {len(invalid)}')
        self.maps={(m['group'],m['number']):m for m in maps}

    @staticmethod
    def _overlap(p: Placement, m: dict, origin_x:int,origin_y:int,w:int,h:int) -> bool:
        return (p.x < origin_x+w and p.y < origin_y+h
                and p.x+m['width']*16 > origin_x
                and p.y+m['height']*16 > origin_y)

    def plan(self,group:int,number:int,center_x:int,center_y:int,w:int,h:int,
             max_depth:int=6) -> tuple[list[Placement],list[dict]]:
        if not(1<=w<=4096 and 1<=h<=4096 and 0<=max_depth<=20):
            raise ValueError('Invalid viewport or depth')
        active=(group,number)
        if active not in self.maps: raise KeyError(active)
        origin_x=center_x-w//2
        origin_y=center_y-h//2
        root=Placement(group,number,0,0,0)
        queue=deque([root])
        placed={active:root}
        conflicts=[]
        while queue:
            p=queue.popleft()
            current=self.maps[(p.group,p.number)]
            if p.depth==max_depth: continue
            for edge in current['connections']:
                dest=tuple(edge['dest'])
                if dest not in self.maps: continue
                other=self.maps[dest]
                dx,dy=connection_delta(current,other,edge)
                new=Placement(dest[0],dest[1],p.x+dx*16,p.y+dy*16,p.depth+1)
                if not self._overlap(new,other,origin_x,origin_y,w,h):continue
                if dest in placed:
                    existing=placed[dest]
                    if (existing.x,existing.y)!=(new.x,new.y):
                        conflicts.append({'from':(p.group,p.number),'to':dest,
                                          'used':[existing.x,existing.y],
                                          'alternate':[new.x,new.y]})
                    continue
                placed[dest]=new
                queue.append(new)
        # Farther maps behind nearer maps, active last.
        return sorted(placed.values(),key=lambda p:(-p.depth,p.group,p.number)),conflicts

    def render(self,group:int,number:int,*,width:int=HD_W,height:int=HD_H,
               center_x:int|None=None,center_y:int|None=None,max_depth:int=6,
               border:str='black') -> tuple[bytes,list[Placement],list[dict]]:
        active=self.maps[(group,number)]
        if center_x is None:center_x=active['width']*8
        if center_y is None:center_y=active['height']*8
        placements,conflicts=self.plan(group,number,center_x,center_y,width,height,max_depth)
        origin_x=center_x-width//2
        origin_y=center_y-height//2
        result=bytearray(b'\x00\x00\x00\xff'*(width*height))
        for p in placements:
            info=self.maps[(p.group,p.number)]
            layout=self.renderer.layout(info['layout'])
            is_active=(p.group,p.number)==(group,number)
            # Border tiles are appropriate for isolated indoor scenes only.
            if is_active and border=='rom' and len(placements)==1:
                return (self.renderer.render(layout,width=width,height=height,
                                             center_x=center_x,center_y=center_y,border='rom'),
                        placements,conflicts)
            frame=self.renderer.render(layout,width=width,height=height,
                                       center_x=center_x-p.x,center_y=center_y-p.y)
            left=max(0,p.x-origin_x)
            right=min(width,p.x+layout.width*16-origin_x)
            top=max(0,p.y-origin_y)
            bottom=min(height,p.y+layout.height*16-origin_y)
            if left>=right or top>=bottom:continue
            for y in range(top,bottom):
                start=(y*width+left)*4
                stop=(y*width+right)*4
                result[start:stop]=frame[start:stop]
        return bytes(result),placements,conflicts


def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--rom',type=Path,required=True)
    p.add_argument('--group',type=int,required=True)
    p.add_argument('--map',type=int,required=True,dest='number')
    p.add_argument('--width',type=int,default=HD_W)
    p.add_argument('--height',type=int,default=HD_H)
    p.add_argument('--center-x',type=int)
    p.add_argument('--center-y',type=int)
    p.add_argument('--border',choices=('black','rom'),default='black')
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args(argv)
    r=ConnectedRenderer(EmeraldRenderer(load_rom(args.rom)))
    pixels,placements,conflicts=r.render(args.group,args.number,width=args.width,height=args.height,
        center_x=args.center_x,center_y=args.center_y,border=args.border)
    save_png_rgba(args.output,args.width,args.height,pixels)
    print('Saved',args.output,'maps',len(placements),'conflicts',len(conflicts))
    for placement in placements: print(asdict(placement))
    return 0


if __name__=='__main__':raise SystemExit(main())
