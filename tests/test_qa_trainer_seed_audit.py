"""ROM-free regression tests for read-only BPEI trainer seed gating."""
import struct
import unittest
from unittest.mock import patch

from research.rom_audit import ROM
from research.save_recovery import FLASH, SECTOR, SIGNATURE, checksum
from research.qa_trainer_seed_audit import (
    latest_saveblock1, map_trainer_templates, trainer_defeated,
    TRAINER_FLAGS_START, FLAGS_OFFSET,
)


def synthetic_flash() -> tuple[bytes, bytes]:
    block=bytearray(4*3968)
    block[4:6]=bytes((0,27))
    struct.pack_into("<hh",block,0,7,54)
    bit=TRAINER_FLAGS_START+213
    block[FLAGS_OFFSET+bit//8] |= 1<<(bit%8)
    buffer=bytearray(FLASH)
    # Original Flash sectors are rotated: never assume section ID == slot.
    for sid in range(14):
        physical=(sid+5)%14
        payload=block[(sid-1)*3968:sid*3968] if 1<=sid<=4 else bytes(3968)
        at=physical*SECTOR
        buffer[at:at+3968]=payload
        struct.pack_into("<HHII",buffer,at+0xFF4,
                         sid,checksum(bytes(payload)),SIGNATURE,18)
    return bytes(buffer),bytes(block)


class TrainerSeedAuditTests(unittest.TestCase):
    def test_save_sections_reassembled_by_id_not_physical_slot(self):
        raw,expected=synthetic_flash()
        recovered,generation=latest_saveblock1(raw)
        self.assertEqual(generation,18)
        self.assertEqual(recovered,expected)
        self.assertTrue(trainer_defeated(recovered[FLAGS_OFFSET:0x139C],213))
        self.assertFalse(trainer_defeated(recovered[FLAGS_OFFSET:0x139C],746))

    def test_rtc_suffix_preserves_flash_sections(self):
        raw,expected=synthetic_flash()
        recovered,generation=latest_saveblock1(raw+bytes(16))
        self.assertEqual((recovered,generation),(expected,18))

    def test_incomplete_save_is_rejected(self):
        raw,_=synthetic_flash()
        data=bytearray(raw)
        data[0xFF8]^=0x55
        # Corrupt the rotated section-9 header.
        self.assertEqual(latest_saveblock1(raw)[1],18)
        with self.assertRaises(ValueError):
            latest_saveblock1(bytes(data[:4096]))

    def test_flag_bit_range_and_input_validation(self):
        flags=bytes(300)
        for value in (-1,0x360):
            with self.assertRaises(ValueError):
                trainer_defeated(flags,value)
        with self.assertRaises(ValueError):
            trainer_defeated(bytes(299),213)
        self.assertFalse(trainer_defeated(flags,213))

    def test_rom_trainer_template_requires_script_witness(self):
        raw=bytearray(1024)
        raw[0xAC:0xB0]=b"BPEI"
        # Fake MapHeader->MapEvents->ObjectEventTemplate, plus script.
        struct.pack_into("<I",raw,0x44,0x08000100)
        raw[0x100]=1
        struct.pack_into("<I",raw,0x104,0x08000150)
        raw[0x150]=7
        struct.pack_into("<hh",raw,0x154,22,46)
        struct.pack_into("<H",raw,0x15C,1)  # trainerType
        struct.pack_into("<I",raw,0x160,0x08000200)
        raw[0x200]=0x5C
        struct.pack_into("<H",raw,0x202,471)
        with patch("research.qa_trainer_seed_audit.read_maps",
                   return_value=[{"group":0,"number":27,"header":0x40}]):
            found=map_trainer_templates(ROM(bytes(raw)),0,27)
            self.assertEqual(found[0]["trainer_id"],471)
            raw[0x200]=0
            with self.assertRaises(ValueError):
                map_trainer_templates(ROM(bytes(raw)),0,27)


if __name__=="__main__":
    unittest.main()
