"""Geometry and geographic QA contracts, without proprietary game data."""
from pathlib import Path
import os,shutil,subprocess,tempfile,unittest
from PIL import Image
from research.qa_transition_torture import compare_terrain,parse_hd_states
from research.qa_capture_video import compare_images
ROOT=Path(__file__).resolve().parents[1]
class ViewportTests(unittest.TestCase):
 def test_native_geometry_of_current_viewport(self):
  gcc=shutil.which("gcc")
  if not gcc:self.skipTest("GCC missing")
  with tempfile.TemporaryDirectory() as folder:
   exe=Path(folder)/"viewport-check.exe"
   subprocess.run([gcc,"-std=c11","-O2","-Wall","-Wextra","-Werror","-Wno-unused-function",
                   str(ROOT/"tests/test_viewport_geometry.c"),"-o",str(exe)],check=True,capture_output=True)
   self.assertIn("VIEWPORT_GEOMETRY_PASS",subprocess.check_output([str(exe)],text=True))
 def test_stock_comparison_480_center_dialogue_and_fixed(self):
  stock=Image.new("RGBA",(240,160),(11,25,39,255))
  hd=Image.new("RGBA",(480,320));hd.paste(stock,(120,80))
  self.assertEqual(compare_images(stock,hd,-1),(0,0))
  hd=stock.resize((480,320),Image.Resampling.NEAREST)
  self.assertEqual(compare_images(stock,hd,-1,2),(0,0))
  hd.putpixel((479,319),(11,25,40,255))
  self.assertEqual(compare_images(stock,hd,-1,2),(1,0))
  hd=Image.new("RGBA",(480,320));hd.paste(stock.crop((0,0,240,114)),(120,80))
  hd.paste(stock.crop((0,114,240,160)),(120,274))
  self.assertEqual(compare_images(stock,hd,114),(0,0))
 def stage(self,cx=240,cy=160,group=0,number=1,source=1):
  im=Image.new("RGBA",(480,320))
  pix=im.load()
  for y in range(320):
   for x in range(480):pix[x,y]=((x+cx-240)%256,(y+cy-160)%256,0,source)
  return dict(meta=dict(world=True,cx=cx,cy=cy,group=group,number=number),stage=im.tobytes(),size=(480,320))
 def test_world_camera_motion_is_not_pixel_motion(self):
  a=self.stage();b=self.stage(cx=242,cy=163)
  r=compare_terrain(a,b,{})
  self.assertFalse(r["unstable"]);self.assertGreater(r["comparable_map_pixels"],1000)
  self.assertEqual(r["camera_shift_world"],[2,3])
 def test_exact_single_blue_bit_and_unknown_source_detected(self):
  a=self.stage();b=self.stage()
  im=Image.frombytes("RGBA",(480,320),b["stage"]);im.putpixel((0,0),(0,0,1,1));b["stage"]=im.tobytes()
  self.assertEqual(compare_terrain(a,b,{})["map_rgb_mismatches"],1)
  im.putpixel((0,0),(0,0,0,0));b["stage"]=im.tobytes()
  self.assertEqual(compare_terrain(a,b,{})["old_map_to_unknown_or_border"],1)
 def test_native_rect_is_excluded(self):
  a=self.stage();b=self.stage()
  im=Image.frombytes("RGBA",(480,320),b["stage"]);im.putpixel((120,80),(255,255,255,1));b["stage"]=im.tobytes()
  self.assertFalse(compare_terrain(a,b,{})["unstable"])
 def test_border_color_changes_are_reported(self):
  a=self.stage(source=2);b=self.stage(source=2)
  im=Image.frombytes("RGBA",(480,320),b["stage"]);im.putpixel((0,0),(0,0,1,2));b["stage"]=im.tobytes()
  r=compare_terrain(a,b,{})
  self.assertEqual(r["backup_border_rgb_mismatches"],1);self.assertTrue(r["unstable"])
 def test_border_disappearing_to_unknown_is_not_silently_approved(self):
  a=self.stage(source=2);b=self.stage(source=2)
  im=Image.frombytes("RGBA",(480,320),b["stage"]);im.putpixel((0,0),(0,0,0,0));b["stage"]=im.tobytes()
  r=compare_terrain(a,b,{})
  self.assertEqual(r["backup_border_to_unknown"],1);self.assertTrue(r["unstable"])
  r=compare_terrain(b,a,{})
  self.assertEqual(r["unknown_to_backup_border"],1);self.assertTrue(r["unstable"])
 def test_map_transform_uses_rom_connection(self):
  maps={(0,1):dict(width=30,height=20,connections=[dict(dest=(0,2),direction="east",offset=0)]),
        (0,2):dict(width=30,height=20,connections=[])}
  a=self.stage(cx=470);b=self.stage(cx=-10,number=2)
  # Both local cameras project to the same global origin; map B world color offset is +480.
  im=Image.frombytes("RGBA",(480,320),b["stage"])
  pix=im.load()
  for y in range(320):
   for x in range(480):
    r,g,blue,alpha=pix[x,y];pix[x,y]=((r+480)%256,g,blue,alpha)
  b["stage"]=im.tobytes()
  r=compare_terrain(a,b,maps)
  self.assertEqual(r["camera_shift_world"],[0,0]);self.assertFalse(r["unstable"])
 def test_geographic_metadata_keeps_frame_for_anomaly_report(self):
  log="QA_HD_FRAME frame=100 map=1 registered=1 extended=1 score=100 ui_top=-1 presentation=1\nQA_HD_STAGE frame=100 map=1 group=0 number=1 cx=240 cy=160 world=1 npcs=1 npc_pixels=10\n"
  self.assertEqual(parse_hd_states(log)[100]["geo"]["frame"],100)
if __name__=="__main__":unittest.main()
