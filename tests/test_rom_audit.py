"""Synthetic fixtures: no Nintendo ROM or graphics."""
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"research"))
import rom_audit as mod


def fixture():
    raw=bytearray(0x800)
    raw[0xAC:0xB0]=b"BPEI"
    def u32(at,value): struct.pack_into('<I',raw,at,value)
    def ptr(at,offset): u32(at,mod.BASE+offset)
    # Group table at 0x180; two map headers in pointer list at 0x100.
    ptr(0x180,0x100)
    ptr(0x100,0x200)
    ptr(0x104,0x240)
    ptr(0x200,0x300)
    ptr(0x240,0x320)
    for hdr,layout,w,h,border,blocks in ((0x200,0x300,10,8,0x350,0x400),(0x240,0x320,12,8,0x358,0x500)):
        raw[hdr+23]=8
        u32(layout,w);u32(layout+4,h)
        ptr(layout+8,border);ptr(layout+12,blocks)
    # Two reciprocal connections.
    ptr(0x200+12,0x420);ptr(0x240+12,0x430)
    u32(0x420,1);ptr(0x424,0x440)
    u32(0x430,1);ptr(0x434,0x44C)
    raw[0x440]=4; raw[0x448]=0;raw[0x449]=1
    raw[0x44C]=3; raw[0x454]=0;raw[0x455]=0
    return bytes(raw)


class TestROMAudit(unittest.TestCase):
    def test_read_only_valid_map_groups(self):
        raw=fixture(); rom=mod.ROM(raw)
        maps=mod.read_maps(rom,table=0x180,groups=1)
        self.assertEqual([(m['group'],m['number']) for m in maps],[(0,0),(0,1)])
        self.assertEqual([m['map_type'] for m in maps],['INDOOR','INDOOR'])
        self.assertEqual([m['width'] for m in maps],[10,12])

    def test_bidirectional_connections(self):
        rom=mod.ROM(fixture())
        maps=mod.read_maps(rom,table=0x180,groups=1)
        self.assertEqual(mod.read_connections(rom,maps),[])
        a=mod.audit_graph(maps)
        self.assertEqual(a['components'],[2]);self.assertEqual(a['cycle_discrepancies'],[])
        self.assertEqual(a['missing_reciprocals'],[])

    def test_distances_and_offsets(self):
        maps=[{'width':10,'height':8},{'width':12,'height':8}]
        self.assertEqual(mod.connection_delta(maps[0],maps[1],{'code':4,'offset':2}),(10,2))
        self.assertEqual(mod.connection_delta(maps[1],maps[0],{'code':3,'offset':-2}),(-10,-2))
        self.assertEqual(mod.connection_delta(maps[0],maps[1],{'code':2,'offset':-4}),(-4,-8))

    def test_detect_nonreciprocal_conflict(self):
        rom=mod.ROM(fixture());maps=mod.read_maps(rom,table=0x180,groups=1)
        mod.read_connections(rom,maps)
        maps[1]['connections'][0]['offset']=2
        a=mod.audit_graph(maps)
        self.assertEqual(len(a['cycle_discrepancies']),1)
        self.assertEqual(a['cycle_discrepancies'][0]['difference_metatiles'],[0,2])

    def test_zip_and_identification(self):
        with tempfile.TemporaryDirectory() as tmp:
            file=Path(tmp)/'homebrew.zip'
            with zipfile.ZipFile(file,'w') as z: z.writestr('fixture.gba',fixture())
            self.assertEqual(mod.load_rom(file),fixture())
            with self.assertRaises(ValueError):mod.ROM(bytes(0x800))

    def test_reject_default_offsets_on_unverified_rom(self):
        with tempfile.TemporaryDirectory() as tmp:
            file=Path(tmp)/'fixture.gba';file.write_bytes(fixture())
            with self.assertRaises(ValueError):mod.audit(file)
            maps,report=mod.audit(file,table=0x180,groups=1)
            self.assertEqual(len(maps),2)
            self.assertEqual(report['map_types'],{'INDOOR':2})

if __name__=='__main__':unittest.main()
