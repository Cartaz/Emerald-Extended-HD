import gzip
import struct
import tempfile
import unittest
import zipfile
from pathlib import Path
from research.save_recovery import checksum,validate_flash,recover_state,recover_zip

def sector(sid,count):
    b=bytearray(b"\xff"*4096)
    b[:3968]=bytes([sid+1])*3968
    struct.pack_into("<HHII",b,0xff4,sid,checksum(b[:3968]),0x08012025,count)
    return bytes(b)

class SaveRecoveryTest(unittest.TestCase):
    def test_two_generations(self):
        flash=b"".join(sector(i,480) for i in range(14))+b"".join(sector(i,481) for i in range(14))+b"\xff"*16384
        self.assertEqual(validate_flash(flash,2)["complete_generations"],[481,480])
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"s.gz"
            prefix=b"GBASTATE"+(4).to_bytes(4,"big")+b"POKEMON EMERBPEI"+bytes(200)
            with gzip.open(p,"wb") as f:f.write(prefix+flash+bytes(100))
            actual,info=recover_state(p)
            self.assertEqual(actual,flash)
            self.assertEqual(info["offset"],len(prefix))
    def test_64k_padding(self):
        raw=b"".join(sector(i,25) for i in range(14))+b"\xff"*8192
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"x.zip"
            with zipfile.ZipFile(p,"w") as z:z.writestr("x.sav",raw)
            actual,info=recover_zip(p)
            self.assertEqual(actual[:65536],raw)
            self.assertEqual(actual[65536:],b"\xff"*65536)
            self.assertEqual(info["latest"],25)
    def test_corrupt_previous_generation(self):
        b=bytearray(b"".join(sector(i,480) for i in range(14))+b"".join(sector(i,481) for i in range(14))+b"\xff"*16384)
        b[0]^=255
        with self.assertRaises(ValueError):
            validate_flash(bytes(b),2)
if __name__=="__main__":unittest.main()
