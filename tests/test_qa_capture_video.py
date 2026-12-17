"""ROM-free targeted-video capture tests. No commercial data is opened."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
from research.qa_capture_video import (compare_images, parse_args,
                                       scan_camera_events, detect_map_warp_scale_leaks,
                                       detect_first_world_scale_leaks,
                                       detect_nonfield_scene_reentry,
                                       route112_startmenu_replay, lavaridge_trainer_replay,
                                       validate_scene_preset, validate_battle_return,
                                       GBA_FPS)

class QaVideoBehaviorTests(unittest.TestCase):
    def test_native_center_exact_and_one_pixel_failure(self):
        stock=Image.new("RGBA",(240,160),(10,30,60,255))
        hd=Image.new("RGBA",(480,320),(0,0,0,255))
        hd.paste(stock,(120,80))
        self.assertEqual(compare_images(stock,hd,-1),(0,0))
        hd.putpixel((121,81),(11,30,60,255))
        self.assertEqual(compare_images(stock,hd,-1),(1,0))

    def test_relocated_dialogue_exact_and_one_pixel_failure(self):
        stock=Image.new("RGBA",(240,160),(90,200,20,255))
        hd=Image.new("RGBA",(480,320),(0,0,0,255))
        hd.paste(stock.crop((0,0,240,114)),(120,80))
        hd.paste(stock.crop((0,114,240,160)),(120,274))
        self.assertEqual(compare_images(stock,hd,114),(0,0))
        hd.putpixel((121,275),(0,0,0,255))
        self.assertEqual(compare_images(stock,hd,114),(0,1))

    def test_fixed_scene_exact_original_153600_rgb_pixels(self):
        stock=Image.new("RGBA",(240,160),(24,77,123,255))
        hd=stock.resize((480,320),Image.Resampling.NEAREST)
        self.assertEqual(compare_images(stock,hd,-1,2),(0,0))
        # The edge pixel lies outside the 240x160 center; older QA missed it.
        hd.putpixel((475,9),(20,40,60,255))
        self.assertEqual(compare_images(stock,hd,-1,2),(1,0))

    def test_fixed_scene_rejects_dialogue_relocation(self):
        stock=Image.new("RGBA",(240,160),(0,0,0,255))
        hd=stock.resize((480,320),Image.Resampling.NEAREST)
        with self.assertRaises(ValueError):
            compare_images(stock,hd,114,2)

    def test_map_to_map_warp_must_switch_only_on_uniform_frame(self):
        sample=lambda frame,mode,map_id,uniform: dict(
            frame=frame,presentation_mode=mode,map_index=map_id,
            stock_frame_uniform=uniform)
        bad=[sample(100,1,2,False),sample(102,0,2,False),
             sample(104,2,2,False),sample(106,1,3,False)]
        self.assertEqual(detect_map_warp_scale_leaks(bad),[104])
        bad[2]["stock_frame_uniform"]=True
        self.assertEqual(detect_map_warp_scale_leaks(bad),[])
        # A genuine fixed-screen battle that returns to the same field map
        # is not mistakenly classified as a warp across two maps.
        bad[-1]["map_index"]=2
        bad[2]["stock_frame_uniform"]=False
        self.assertEqual(detect_map_warp_scale_leaks(bad),[])

    def test_first_world_fade_disallows_visible_player_zoom(self):
        def f(n,mode,uniform,player,field=True):
            return dict(frame=n,presentation_mode=mode,
                        stock_frame_uniform=uniform,
                        original_field_callback=field,
                        field_player_active=player)
        frames=[f(5992,2,True,False),
                f(5998,2,False,True),
                f(6008,2,False,True),
                f(6012,1,False,True)]
        self.assertEqual(detect_first_world_scale_leaks(frames),[5998,6008])
        frames[1]["presentation_mode"]=0
        frames[2]["presentation_mode"]=0
        self.assertEqual(detect_first_world_scale_leaks(frames),[])
        # Title scene without a real player must remain full 4x.
        frames[1]["presentation_mode"]=2
        frames[1]["field_player_active"]=False
        self.assertEqual(detect_first_world_scale_leaks(frames),[])
        # A stale but active player during the intro cannot prove a field
        # frame. This is the same failure class as the live frame 214.
        frames[1]["field_player_active"]=True
        frames[1]["original_field_callback"]=False
        self.assertEqual(detect_first_world_scale_leaks(frames),[])

    def test_nonfield_callback_prevents_old_world_reentry(self):
        def sample(frame, mode, cb_field, map_index=27, battle=False):
            return dict(frame=frame, presentation_mode=mode,
                        original_field_callback=cb_field,
                        original_battle_active=battle, map_index=map_index)
        old=[sample(5832,1,True),
             sample(5836,0,False),sample(5842,2,False),
             sample(5850,1,False),sample(5852,0,False),
             sample(5858,2,False),sample(5886,1,False),
             sample(5922,2,False),sample(5930,2,False,battle=True)]
        self.assertEqual(detect_nonfield_scene_reentry(old),[5850,5886])
        repaired=[dict(x,presentation_mode=(2 if x["frame"] in (5850,5886)
                                          else x["presentation_mode"]))
                  for x in old]
        self.assertEqual(detect_nonfield_scene_reentry(repaired),[])
        # Callback2 returning to overworld allows the authentic old map.
        repaired.append(sample(6300,1,True))
        self.assertEqual(detect_nonfield_scene_reentry(repaired),[])
        # A different verified map can also resume without a same-map leak.
        repaired[-1]=sample(6300,1,False,map_index=28)
        self.assertEqual(detect_nonfield_scene_reentry(repaired),[])
        # Older builds with no RAM witness are explicitly unknown, not false
        # claims that an existing gameplay scene was a battle.
        self.assertEqual(detect_nonfield_scene_reentry(
            [sample(5842,2,None),sample(5850,1,None)]),[])

    def test_generated_menu_replays_reuse_one_original_source(self):
        # Entirely synthetic: do not open copyrighted ROM or private saves.
        source="1 0\n4700 0\n4701 128\n"
        for kind in ("bag","party"):
            opening=route112_startmenu_replay(source,scene=kind,close_menu=False).splitlines()
            closing=route112_startmenu_replay(source,scene=kind,close_menu=True).splitlines()
            self.assertEqual(opening[:2],["1 0","4700 0"])
            self.assertEqual(closing[:len(opening)],opening)
            self.assertEqual(opening[-2:],["4800 1","4810 0"])
            self.assertEqual(closing[-4:],["5210 2","5220 0","5570 2","5580 0"])
        self.assertEqual(route112_startmenu_replay(source,scene="bag",close_menu=False)
                         .splitlines()[-4:],["4780 128","4790 0","4800 1","4810 0"])
        self.assertEqual(route112_startmenu_replay(source,scene="party",close_menu=False)
                         .splitlines()[-4:],["4760 128","4770 0","4800 1","4810 0"])
        with self.assertRaises(ValueError):
            route112_startmenu_replay("1 0\n4699 0\n",scene="bag",close_menu=False)
        with self.assertRaises(ValueError):
            route112_startmenu_replay(source,scene="unknown",close_menu=False)

    def test_lavaridge_trainer_replay_uses_original_joypad_anchor(self):
        source="1 0\n3639 0\n4201 16\n"
        events=lavaridge_trainer_replay(source).splitlines()
        self.assertEqual(events[:2],["1 0","3639 0"])
        self.assertEqual(events[2:6],
                         ["4201 128","4340 32","4400 64","4520 32"])
        self.assertEqual(events[-4:],
                         ["5880 1","5892 0","6000 1","6012 0"])
        self.assertEqual([int(e.split()[0]) for e in events],
                         sorted(int(e.split()[0]) for e in events))
        with self.assertRaises(ValueError):
            lavaridge_trainer_replay("1 0\n3639 1\n")
        with self.assertRaises(ValueError):
            lavaridge_trainer_replay("1 0\n3639 0\n3600 1\n")

    def test_battle_return_requires_real_overworld_callback(self):
        sample=lambda battle,field,mode: dict(
            original_battle_active=battle,
            original_field_callback=field,
            presentation_mode=mode)
        valid=[sample(True,False,2),sample(True,False,2),
               sample(False,True,2)]
        self.assertEqual(validate_battle_return(valid),[])
        self.assertIn("missing_authenticated_battle",
                      validate_battle_return([sample(False,True,2)]))
        self.assertIn("original_overworld_not_restored",
                      validate_battle_return([sample(True,False,2)]))
        # An indoor map can return to callback2=overworld while remaining
        # FULL 4x because its HD camera is unverified.
        self.assertEqual(validate_battle_return(
            [sample(True,False,2),sample(False,True,2)]),[])

    def test_intro_preset_rejects_shrunken_title_with_exact_center(self):
        # This regression was invisible to the old center-only RGB check.
        frames=[{"frame":212,"presentation_mode":2},
                {"frame":214,"presentation_mode":0},
                {"frame":216,"presentation_mode":0}]
        self.assertEqual(validate_scene_preset("intro",frames),
                         ["intro_not_fullscreen_frame_214"])
        self.assertEqual(validate_scene_preset(
            "intro",[dict(frame=f["frame"],presentation_mode=2)
                     for f in frames]),[])

    def test_fixed_menu_scene_requirements_include_original_callback(self):
        def sample(mode, field, callback=None):
            return dict(presentation_mode=mode,original_field_callback=field,
                        original_callback2=callback,original_battle_active=False)
        for kind,cb in (("borsa",0x081AA855),("squadra",0x081AFCB9)):
            opening=[sample(1,True,0x08085E71),sample(0,False),
                     sample(2,False,cb)]
            closing=[sample(2,True,0x08085E71),sample(1,True,0x08085E71)]
            self.assertEqual(validate_scene_preset(kind+"-apertura",opening),[])
            self.assertEqual(validate_scene_preset(kind+"-ritorno",closing),[])
            wrong=[sample(1,True),sample(2,False,0x081AA855
                    if kind=="squadra" else 0x081AFCB9)]
            self.assertIn("missing_authenticated_"+kind+"_callback",
                          validate_scene_preset(kind+"-apertura",wrong))
            self.assertIn("world_not_restored_after_"+kind,
                          validate_scene_preset(kind+"-ritorno",
                                                [sample(2,True),sample(2,True)]))
            self.assertIn("missing_authenticated_world_camera",
                          validate_scene_preset(kind+"-ritorno",[sample(2,True)]))
        self.assertEqual(validate_scene_preset(None,[sample(2,True)]),[])

    def test_pokenav_route_reuses_original_field_replay(self):
        source="1 0\n4700 0\n4701 128\n"
        opening=route112_startmenu_replay(
            source,scene="pokenav",close_menu=False).splitlines()
        closing=route112_startmenu_replay(
            source,scene="pokenav",close_menu=True).splitlines()
        self.assertEqual(opening[:2],["1 0","4700 0"])
        self.assertEqual(opening[-6:],
                         ["4780 128","4790 0","4800 128",
                          "4810 0","4820 1","4830 0"])
        self.assertEqual(closing[:len(opening)],opening)
        self.assertEqual(closing[-4:],
                         ["5260 2","5270 0","5580 2","5590 0"])

    def test_pokenav_callback_must_be_original_and_return_to_world(self):
        def f(mode,cb,field):
            return dict(presentation_mode=mode,
                        original_callback2=cb,
                        original_field_callback=field,
                        original_battle_active=False)
        opening=[f(2,0x081C6F09,False)]
        closing=[f(2,0x08085E71,True),f(1,0x08085E71,True)]
        # The opening clip starts after the transition: the original
        # full-screen callback, not a prior WORLD sample, verifies it.
        self.assertEqual(validate_scene_preset("pokenav-apertura",opening),[])
        self.assertEqual(validate_scene_preset(
            "pokenav-ritorno",closing),[])
        wrong=[f(1,0x08085E71,True),f(2,0x081AA855,False)]
        self.assertIn("missing_authenticated_pokenav_callback",
                      validate_scene_preset("pokenav-apertura",wrong))

    def test_view_state_timeline(self):
        events=scan_camera_events(
            "HD_VIEW_STATE frame=3434 enabled=0 map_index=78 registered=0\n"
            "HD_VIEW_STATE frame=3528 enabled=1 map_index=129 registered=1\n")
        self.assertEqual([(e["frame"],e["extended"]) for e in events],
                         [(3434,0),(3528,1)])

    def test_clip_length_and_input_validation(self):
        with self.assertRaises(SystemExit):
            parse_args(["--start-frame","123","--every","0"])
        with self.assertRaises(SystemExit):
            parse_args(["--start-frame","123","--seconds","90"])
        self.assertGreater(GBA_FPS,59.7)
        self.assertLess(GBA_FPS,59.8)

    def test_native_capture_never_overwrites_file(self):
        gcc=shutil.which("gcc")
        if not gcc:self.skipTest("GCC unavailable")
        with tempfile.TemporaryDirectory() as folder:
            exe=Path(folder)/"qa_capture_test.exe"
            source=ROOT/"tests/test_qa_capture_header.c"
            subprocess.run([gcc,"-std=c11","-O2","-Wall","-Wextra","-Werror",
                            str(source),"-o",str(exe)],check=True,capture_output=True)
            out=Path(folder)/"record.rgba"
            test=subprocess.run([str(exe),str(out)],check=True,capture_output=True,text=True)
            self.assertIn("QA_CAPTURE_ROM_FREE_PASS",test.stdout)
            self.assertEqual(out.stat().st_size,16)

if __name__=="__main__":
    unittest.main()
