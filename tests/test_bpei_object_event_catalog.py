"""Synthetic ROM-free verification for BPEI ObjectEventTemplate parsing."""
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"research"))
from bpei_object_event_catalog import extract_map_objects, audit
from rom_audit import ROM, BASE


def fixture():
    buf = bytearray(4096)
    buf[0xAC:0xB0] = b"BPEI"
    struct.pack_into("<I",buf,0x100+4,BASE+0x200)
    buf[0x200] = 2
    struct.pack_into("<I",buf,0x200+4,BASE+0x300)
    buf[0x300]=1
    buf[0x301]=64
    struct.pack_into("<hh",buf,0x304,12,6)
    buf[0x308]=3
    buf[0x309]=7
    buf[0x30A]=0x21
    struct.pack_into("<H",buf,0x314,0x0344)
    at=0x318
    buf[at]=2
    buf[at+1]=7
    struct.pack_into("<hh",buf,at+4,24,6)
    buf[at+8]=3
    buf[at+9]=12
    struct.pack_into("<H",buf,at+0x14,0)
    m={"group":0,"number":9,"header":0x100,
       "width":20,"height":20,"map_type":"TOWN"}
    return buf,m


class ObjectEventCatalogTests(unittest.TestCase):
    def test_verified_fields_and_visibility_unknown(self):
        data,m=fixture()
        r=extract_map_objects(ROM(bytes(data)),m)
        self.assertEqual(r["map"],"0:9")
        self.assertEqual(r["template_count"],2)
        a,b=r["objects"]
        self.assertEqual((a["x"],a["y"],a["graphics_id"]),(12,6,64))
        self.assertEqual(a["flag_id"],0x0344)
        self.assertEqual((a["movement_range_x"],a["movement_range_y"]),(1,2))
        self.assertTrue(a["within_layout"])
        self.assertFalse(b["within_layout"])
        self.assertEqual(a["visibility"],"UNKNOWN_UNTIL_EMULATOR_RUNTIME")

    def test_duplicate_ids_rejected(self):
        data,m=fixture()
        data[0x318]=1
        with self.assertRaisesRegex(ValueError,"Duplicate"):
            extract_map_objects(ROM(bytes(data)),m)

    def test_unverified_rom_rejected_by_catalog(self):
        data,_=fixture()
        with self.assertRaisesRegex(ValueError,"authenticated Italian"):
            audit(bytes(data))

    def test_unsafe_count_rejected(self):
        data,m=fixture()
        data[0x200]=129
        with self.assertRaisesRegex(ValueError,"Implausible"):
            extract_map_objects(ROM(bytes(data)),m)

    def test_events_pointer_outside_rom_rejected(self):
        data,m=fixture()
        struct.pack_into("<I",data,0x104,BASE+0x5000)
        with self.assertRaises(ValueError):
            extract_map_objects(ROM(bytes(data)),m)

    def test_missing_event_list_is_empty(self):
        data,m=fixture()
        struct.pack_into("<I",data,0x104,0)
        self.assertEqual(extract_map_objects(ROM(bytes(data)),m)["objects"],[])


if __name__=="__main__":
    unittest.main()
