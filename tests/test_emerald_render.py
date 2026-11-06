"""No commercial GBA data: generated synthetic tile and palette fixtures."""
import ctypes
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT / 'research'))
from emerald_render import EmeraldRenderer, save_png_rgba
from rom_audit import BASE


def fake_rom():
    d=bytearray(0x8000)
    d[0xAC:0xB0]=b'BPEI'
    def p(at,offset): struct.pack_into('<I',d,at,BASE+offset)
    def u32(at,v): struct.pack_into('<I',d,at,v)
    def u16(at,v): struct.pack_into('<H',d,at,v)
    # Layout: 4 x 3 16px metatiles; border is metatile 1 in every cell.
    u32(0x300,4);u32(0x304,3)
    p(0x308,0x400);p(0x30C,0x420)
    p(0x310,0x600);p(0x314,0x620)
    for i in range(4): u16(0x400+i*2,1)
    for i in range(12): u16(0x420+i*2,0)
    for ts,gfx,palette,meta in [(0x600,0x1000,0x2000,0x3000),(0x620,0x1400,0x2400,0x3500)]:
        d[ts]=0; p(ts+4,gfx);p(ts+8,palette);p(ts+12,meta)
        u16(palette+2,0x001F)  # red
        u16(palette+4,0x03E0)  # green
        u16(palette+6,0x7C00)  # blue
        # Entire 8x8 tile 0 is red (index 1), tile 2 is blue (index 3).
        d[gfx:gfx+32]=b'\x11'*32
        d[gfx+64:gfx+96]=b'\x33'*32
        # Tile 1 is transparent except green at top left.
        d[gfx+32]=2
    # Metatile 0: red background with translucent green layer.
    for j in range(4):
        u16(0x3000+j*2,0)
        u16(0x3000+8+j*2,1)
    # Metatile 1: blue background with sparse green overlay.
    for j in range(4):
        u16(0x3010+j*2,2)
        u16(0x3010+8+j*2,1)
    return bytes(d)


class TestEmeraldRender(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data=fake_rom()
        cls.renderer=EmeraldRenderer(cls.data,require_known_rom=False)
        cls.layout=cls.renderer.layout(0x300)

    def test_requires_verified_rom_by_default(self):
        with self.assertRaises(ValueError):
            EmeraldRenderer(self.data)

    def test_size_transparency_and_border(self):
        out=self.renderer.render(self.layout,width=80,height=64,center_x=24,center_y=16)
        def pixel(x,y): return out[(y*80+x)*4:(y*80+x+1)*4]
        self.assertEqual(len(out),80*64*4)
        self.assertEqual(pixel(0,0),bytes((0,0,0,255)))
        self.assertEqual(pixel(16,16),bytes((0,255,0,255)))
        self.assertEqual(pixel(17,16),bytes((255,0,0,255)))
        self.assertEqual(pixel(31,31),bytes((255,0,0,255)))

    def test_rom_border_preserves_original_metatile(self):
        out=self.renderer.render(self.layout,width=80,height=64,center_x=24,center_y=16,border='rom')
        def pixel(x,y): return out[(y*80+x)*4:(y*80+x+1)*4]
        self.assertEqual(pixel(1,1),bytes((0,0,255,255)))
        self.assertEqual(pixel(16,16),bytes((0,255,0,255)))

    def test_bounded_original_border_and_phase(self):
        """At metatile -7 render the ROM border; at -8 leave black."""
        renderer=self.renderer
        layout=self.layout
        rgba=renderer.render(layout,width=320,height=64,center_x=32,
                             center_y=16,border='rom')
        def px(x,y):
            return rgba[(y*320+x)*4:(y*320+x+1)*4]
        self.assertEqual(px(0,20),bytes((0,0,0,255)))  # -8
        self.assertEqual(px(16,20),bytes((0,0,255,255)))  # -7, ROM border
        with self.assertRaises(ValueError):
            renderer.render(layout,border='rom',border_radius_metatiles=8)

    def test_invalid_dimensions_and_border_mode(self):
        for kwargs in ({'width':0},{'height':0},{'width':4097},{'border':'extend-anyway'}):
            with self.assertRaises(ValueError):
                self.renderer.render(self.layout,**kwargs)

    def test_lz77_literal_and_invalid_backreference(self):
        d=bytearray(self.data)
        d[0x5000:0x5008]=b'\x10\x03\x00\x00\x00ABC'
        test=EmeraldRenderer(bytes(d),require_known_rom=False)
        self.assertEqual(test._lz77(0x5000),b'ABC')
        d[0x5000:0x5006]=b'\x10\x03\x00\x00\x80\x00'
        with self.assertRaises(ValueError):
            EmeraldRenderer(bytes(d),require_known_rom=False)._lz77(0x5000)

    def test_stdlib_png_round_trip(self):
        pixels=self.renderer.render(self.layout,width=80,height=64,center_x=24,center_y=16)
        with tempfile.TemporaryDirectory() as t:
            path=Path(t)/'test.png'
            save_png_rgba(path,80,64,pixels)
            data=path.read_bytes()
            self.assertTrue(data.startswith(b'\x89PNG\r\n\x1a\n'))
            start=data.index(b'IDAT')+4
            length=struct.unpack_from('>I',data,start-8)[0]
            raw=zlib.decompress(data[start:start+length])
            self.assertEqual(b''.join(raw[y*(1+80*4)+1:(y+1)*(1+80*4)] for y in range(64)),pixels)

    def test_native_renderer_pixel_parity_on_synthetic_rom(self):
        if not shutil.which('gcc'):
            self.skipTest('gcc is unavailable')
        with tempfile.TemporaryDirectory() as t:
            so=Path(t)/'lib.so'
            subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-O2','-fPIC','-shared',
                            str(ROOT/'research/native/emerald_map.c'),'-o',str(so)],check=True)
            library=ctypes.CDLL(str(so))
            c=library.emerald_map_render
            c.argtypes=[ctypes.POINTER(ctypes.c_ubyte),ctypes.c_size_t,ctypes.c_size_t,
                        ctypes.c_int,ctypes.c_int,ctypes.POINTER(ctypes.c_ubyte),
                        ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint]
            c.restype=ctypes.c_int
            inp=(ctypes.c_ubyte*len(self.data)).from_buffer_copy(self.data)
            for w,h,cx,cy in [(80,64,24,16),(240,160,27,21),(480,320,31,27)]:
                target=(ctypes.c_ubyte*(w*h*4))()
                self.assertEqual(c(inp,len(self.data),0x300,cx,cy,target,w*4,w,h),0)
                py=self.renderer.render(self.layout,width=w,height=h,center_x=cx,center_y=cy)
                self.assertEqual(bytes(target),py)
            if sys.platform == 'win32':
                # On Windows a loaded DLL cannot be deleted by TemporaryDirectory.
                # The test is finished, so release the native test fixture now.
                free_library = ctypes.windll.kernel32.FreeLibrary
                free_library.argtypes = [ctypes.c_void_p]
                free_library.restype = ctypes.c_int
                self.assertTrue(free_library(library._handle))


if __name__ == '__main__': unittest.main()
