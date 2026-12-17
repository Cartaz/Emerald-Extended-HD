"""Read the shared C presentation contract; do not duplicate viewport dimensions."""
from pathlib import Path
import re
_header=(Path(__file__).parent/"native/hd_viewport.h").read_text(encoding="utf-8")
def _value(name: str) -> int:
    match=re.search(r"^#define "+name+r" (\d+)$",_header,re.MULTILINE)
    if not match:raise RuntimeError("Missing viewport constant: "+name)
    return int(match[1])
GBA_W,GBA_H=(_value(name) for name in ("SM_GBA_W","SM_GBA_H"))
HD_W,HD_H=(_value(name) for name in ("SM_HD_W","SM_HD_H"))
GBA_SIZE=(GBA_W,GBA_H)
HD_SIZE=(HD_W,HD_H)
CENTER=((HD_W-GBA_W)//2,(HD_H-GBA_H)//2)
SCENE_SCALE=HD_W//GBA_W


# Legacy dimensions are an archive format, not a runtime mode.
ARCHIVED_HD_SIZES=(HD_SIZE,(960,640))
def native_box(size: tuple[int,int]) -> tuple[int,int,int,int]:
    if size not in ARCHIVED_HD_SIZES:raise ValueError("Unsupported HD capture dimensions")
    width,height=size
    left,top=(width-GBA_W)//2,(height-GBA_H)//2
    return left,top,left+GBA_W,top+GBA_H
