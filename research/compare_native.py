#!/usr/bin/env python3
"""Optional private-ROM regression: compare Python vs C framebuffer per map.

Never uploads or saves ROM images. Requires local C compiler + original BPEI ROM.
"""
from __future__ import annotations
import argparse
import ctypes
import json
import platform
import subprocess
import tempfile
from pathlib import Path
from emerald_render import EmeraldRenderer
from rom_audit import load_rom

HERE=Path(__file__).resolve().parent

def compare(rom_path:Path, w:int=240,h:int=160, dx:int=3,dy:int=7, compiler:str='gcc') -> dict:
    raw=load_rom(rom_path)
    renderer=EmeraldRenderer(raw)
    if not (0<w<=4096 and 0<h<=4096):raise ValueError('Invalid viewport')
    suffix={'Windows':'.dll','Darwin':'.dylib'}.get(platform.system(),'.so')
    with tempfile.TemporaryDirectory(prefix='smeraldo-hd-') as tmp:
        lib_path=Path(tmp)/('emerald_native'+suffix)
        command=[compiler,'-std=c11','-O2','-Wall','-Wextra','-Werror','-shared']
        if platform.system()!='Windows':command.append('-fPIC')
        subprocess.run(command+[str(HERE/'native/emerald_map.c'),'-o',str(lib_path)],check=True)
        lib=ctypes.CDLL(str(lib_path))
        c=lib.emerald_map_render
        c.argtypes=[ctypes.POINTER(ctypes.c_ubyte),ctypes.c_size_t,ctypes.c_size_t,
                    ctypes.c_int,ctypes.c_int,ctypes.POINTER(ctypes.c_ubyte),
                    ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint]
        c.restype=ctypes.c_int
        src=(ctypes.c_ubyte*len(raw)).from_buffer_copy(raw)
        mismatches=[];errors=[];verified=0
        for (group,number),offset in sorted(renderer.maps().items()):
            try:
                lay=renderer.layout(offset)
                cx=lay.width*8+dx
                cy=lay.height*8+dy
                py=renderer.render(lay,width=w,height=h,center_x=cx,center_y=cy)
                dst=(ctypes.c_ubyte*(w*h*4))()
                code=c(src,len(raw),offset,cx,cy,dst,w*4,w,h)
                if code!=0:
                    errors.append({'map':[group,number],'C_error':code});continue
                c_bytes=bytes(dst)
                if py!=c_bytes:
                    first=next(i for i,(a,b) in enumerate(zip(py,c_bytes)) if a!=b)
                    mismatches.append({'map':[group,number],
                        'first_difference':{'pixel':[first//4%w,first//(4*w)],'channel':first%4,
                                            'python':py[first],'C':c_bytes[first]}})
                else:verified+=1
            except Exception as exc:
                errors.append({'map':[group,number],'error':str(exc)})
        result = {'maps':len(renderer.maps()),'identical':verified,'mismatches':mismatches,
                  'errors':errors,'viewport':[w,h],'camera_offset_px':[dx,dy],
                  'note':'Offline static decoder comparison; not mGBA gameplay validation'}
        if platform.system() == 'Windows':
            # Windows locks loaded DLLs: release the test fixture before temp cleanup.
            free_library = ctypes.windll.kernel32.FreeLibrary
            free_library.argtypes = [ctypes.c_void_p]
            free_library.restype = ctypes.c_int
            if not free_library(lib._handle):
                raise OSError('Cannot unload temporary native renderer DLL')
        return result


def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--rom',type=Path,required=True)
    p.add_argument('--width',type=int,default=240)
    p.add_argument('--height',type=int,default=160)
    p.add_argument('--dx',type=int,default=3)
    p.add_argument('--dy',type=int,default=7)
    p.add_argument('--compiler',default='gcc')
    p.add_argument('--output',type=Path)
    args=p.parse_args(argv)
    result=compare(args.rom,args.width,args.height,args.dx,args.dy,args.compiler)
    text=json.dumps(result,indent=2)+'\n'
    if args.output:
        args.output.parent.mkdir(parents=True,exist_ok=True)
        args.output.write_text(text,encoding='utf-8')
    print(text)
    return 0 if result['identical']==result['maps'] else 1

if __name__=='__main__':raise SystemExit(main())
