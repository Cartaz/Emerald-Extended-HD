#!/usr/bin/env python3
"""Private video QA: same input/frame on independent stock and HD mGBA.

Frame-exact RGB comparisons are performed on emulator buffers BEFORE encoding.
The MP4 is for human visual inspection only, NOT the pixel parity authority.
Stock's 240x160 framebuffer is integer-upscaled next to the logical HD
presentation, with emulated frame/map/camera status overlaid.

The C capture path stores 90 frames from each independent process during one
continuous replay; temporary raw buffers are deleted when finished. Only
video, structured diagnostics, logs and manifest remain in ignored local-output.
No ROM or source save is written, uploaded, embedded or modified.
"""
from __future__ import annotations

import argparse
from datetime import datetime
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from typing import Iterator

from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from research.run_private_exploration import read_rom
from research.save_recovery import validate_mgba_savedata

STOCK_SIZE = (240, 160)
from research.viewport import HD_SIZE,HD_W,HD_H,CENTER,SCENE_SCALE
WIDTH, HEIGHT = HD_W*2, HD_H+40
GBA_FPS = 16777216 / 280896
MAX_CAPTURE_FRAMES = 180
PRESETS = {
    "centro-entrata": (3390, "local-output/evidence-113211/replay.txt",
                       "Salvataggi_privati/zone-seeds/Z08.sav"),
    "centro-uscita": (3650, "local-output/evidence-113211/replay.txt",
                      "Salvataggi_privati/zone-seeds/Z08.sav"),
    "albanova-dialogo": (7240, "generated:intro", None),
    # A real existing Flash save exposes the stale intro ObjectEvent that
    # caused the recorded title to shrink at frame 214.
    "intro": (190, None, "Salvataggi_privati/zone-seeds/Z08.sav"),
    "menu": (5700, "generated:menu", None),
    "primo-ingresso": (5920, "generated:intro", None),
    "lotta-numel": (5810, "Salvataggi_privati/zone-seeds/Z08.numel-battle.txt",
                    "Salvataggi_privati/zone-seeds/Z08.sav"),
    "allenatore-cuordilava": (5380, "generated:lavaridge-trainer",
                              "Salvataggi_privati/zone-seeds/Z08.sav"),
    "borsa-apertura": (4800, "generated:route112-bag-open",
                       "Salvataggi_privati/zone-seeds/Z08.sav"),
    "borsa-ritorno": (5550, "generated:route112-bag-return",
                      "Salvataggi_privati/zone-seeds/Z08.sav"),
    "squadra-apertura": (4800, "generated:route112-party-open",
                         "Salvataggi_privati/zone-seeds/Z08.sav"),
    "squadra-ritorno": (5550, "generated:route112-party-return",
                        "Salvataggi_privati/zone-seeds/Z08.sav"),
    "pokenav-apertura": (4850, "generated:route112-pokenav-open",
                        "Salvataggi_privati/zone-seeds/Z08.sav"),
    "pokenav-ritorno": (5570, "generated:route112-pokenav-return",
                       "Salvataggi_privati/zone-seeds/Z08.sav"),
}
FRAME_PATTERN = re.compile(
    r"QA_HD_FRAME frame=(\d+) map=(-?\d+) registered=(\d+) extended=(\d+) score=(-?\d+) ui_top=(-?\d+)(?: presentation=(\d+))?(?: field_player=(\d+))?(?: callback2=0x([0-9a-fA-F]+) battle=(\d+)(?: field_cb=(\d+) valid_cb=(\d+))?)?"
)
VIEW_PATTERN = re.compile(r"HD_VIEW_STATE frame=(\d+) enabled=(\d+) map_index=(-?\d+) registered=(\d+)")
MAP_PATTERN = re.compile(r"world-map-change:(\d+):(\d+) frame=(\d+)")


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expect-battle", action="store_true",
                        help="Require original BPEI battle flag and no world-map presentation during battle")
    parser.add_argument("--expect-battle-return", action="store_true",
                        help="Require a real battle-to-overworld callback/flag return in captured frames")
    parser.add_argument("--expect-first-world", action="store_true",
                        help="Treat this replay specifically as first intro-to-world transition; not battle return")
    parser.add_argument("--preset", choices=PRESETS,
                        help="Known authentic warp/dialogue replay; auto-selects input/save/start")
    parser.add_argument("--start-frame", type=int, help="First original GBA frame captured")
    parser.add_argument("--seconds", type=float, default=None,
                        help="~3 seconds of authentic game time; max 6 seconds")
    parser.add_argument("--every", type=int, default=2,
                        help="Capture every N original frames (1..4); default ~30fps")
    parser.add_argument("--script", type=Path, help="Authentic GBA input-mask replay")
    parser.add_argument("--save", type=Path, help="Private original Flash128(+RTC) seed, read-only")
    parser.add_argument("--hd-bin", type=Path,
                        default=ROOT / "local-build/bin/SmeraldoHD_World_HD.exe")
    parser.add_argument("--stock-bin", type=Path,
                        default=ROOT / "local-build/bin/mgba_local_scout.exe")
    parser.add_argument("--output-dir", type=Path,
                        help="New private output folder; refuses pre-existing folder")
    args = parser.parse_args(argv)
    args.generated_replay = None
    if args.expect_battle_return:
        args.expect_battle=True
    if args.preset:
        start, script, save = PRESETS[args.preset]
        if args.start_frame is None: args.start_frame = start
        if args.script is None and script:
            if script.startswith("generated:"):
                args.generated_replay=script.partition(":")[2]
            else:
                args.script = ROOT / script
        if args.preset=="primo-ingresso":
            args.expect_first_world=True
        if args.preset in ("lotta-numel","allenatore-cuordilava"):
            args.expect_battle=True
        if args.save is None and save: args.save = ROOT / save
    if args.seconds is None:
        args.seconds = 6.0 if args.preset in ("intro","lotta-numel","allenatore-cuordilava","borsa-apertura","borsa-ritorno","squadra-apertura","squadra-ritorno","pokenav-apertura","pokenav-ritorno") else 3.0
    if not args.start_frame or args.start_frame < 1 or args.start_frame > 100000:
        parser.error("Use --preset or --start-frame N (1..100000)")
    if args.every not in (1, 2, 3, 4):
        parser.error("--every must be 1..4")
    if not 0 < args.seconds <= 6:
        parser.error("--seconds must be >0 and <=6")
    args.count = math.ceil(args.seconds * GBA_FPS / args.every)
    if args.count > MAX_CAPTURE_FRAMES:
        parser.error("Capture exceeds 180 frames; use --every 2..4 or a shorter clip")
    args.last_frame = args.start_frame + (args.count-1)*args.every
    if args.last_frame > 100000:
        parser.error("Capture ends after frame 100000")
    if args.generated_replay and (args.generated_replay.startswith("route112-") or
                                  args.generated_replay=="lavaridge-trainer"):
        seed=ROOT/"Salvataggi_privati/zone-seeds/Z08.numel-battle.txt"
        if not seed.is_file():
            parser.error("Private original field replay missing: Z08.numel-battle.txt")
    if args.script and not args.script.is_file():
        parser.error(f"Replay not found: {args.script}")
    if args.save:
        if not args.save.is_file(): parser.error(f"Save not found: {args.save}")
        validate_mgba_savedata(args.save.read_bytes())
    if not args.hd_bin.is_file() or not args.stock_bin.is_file():
        parser.error("QA binary missing; compile SmeraldoHD_Clip_QA and mgba_local_scout_QA first")
    return args


def compare_images(stock: Image.Image, hd: Image.Image, ui_top: int,
                   presentation: int = 1) -> tuple[int, int]:
    """Pixel comparison BEFORE encoding: full fixed scenes or native/relocated UI."""
    width,height=hd.size
    if stock.size!=(240,160) or width<240 or height<160 or width*2!=height*3:
        raise ValueError("Invalid GBA/HD image dimensions")
    left,top=(width-240)//2,(height-160)//2
    # Presentation 2 is exact integer nearest: all HD RGB pixels have
    # an original source. This is stronger than center-only comparisons.
    if presentation == 2:
        if ui_top >= 0:
            raise ValueError("Fixed scene may not relocate a field dialogue")
        enlarged = stock.resize(hd.size, Image.Resampling.NEAREST).convert("RGB")
        return count_rgb_differences(enlarged, hd.convert("RGB")), 0
    if presentation not in (0,1):
        raise ValueError(f"Unrecognized HD presentation state: {presentation}")
    # Use exact 8-bit RGB before lossy encoding. Alpha is not a GBA color.
    if ui_top < 0:
        a = stock.convert("RGB")
        b = hd.crop((left, top, left+240, top+160)).convert("RGB")
        return count_rgb_differences(a, b), 0
    if not 0 < ui_top < 160:
        raise ValueError(f"Invalid original dialogue start: {ui_top}")
    top1 = stock.crop((0,0,240,ui_top)).convert("RGB")
    top2 = hd.crop((left,top,left+240,top+ui_top)).convert("RGB")
    bottom1 = stock.crop((0,ui_top,240,160)).convert("RGB")
    bottom2 = hd.crop((left,height-(160-ui_top),left+240,height)).convert("RGB")
    return count_rgb_differences(top1,top2), count_rgb_differences(bottom1,bottom2)


def route112_startmenu_replay(original: str, *, scene: str, close_menu: bool) -> str:
    """One verified path, two real ROM menu scenes, normal joypad only."""
    if scene not in ("bag","party","pokenav"):
        raise ValueError("Unsupported observed Route 112 scene")
    prefix=[]
    for line in original.splitlines():
        columns=line.split()
        if len(columns)!=2:
            raise ValueError("Invalid original joypad event")
        frame,keys=map(int,columns)
        if frame<=4700:
            prefix.append((frame,keys))
    if not prefix or prefix[0]!=(1,0) or prefix[-1]!=(4700,0):
        raise ValueError("Original Route 112 replay anchor not verified")
    actions=[(4701,8),(4710,0),(4760,128),(4770,0)]
    if scene in ("bag","pokenav"):
        actions.extend([(4780,128),(4790,0)])
    if scene=="pokenav":
        actions.extend([(4800,128),(4810,0),(4820,1),(4830,0)])
    else:
        actions.extend([(4800,1),(4810,0)])
    if close_menu:
        if scene=="pokenav":
            actions.extend([(5260,2),(5270,0),(5580,2),(5590,0)])
        else:
            actions.extend([(5210,2),(5220,0),(5570,2),(5580,0)])
    return "".join(f"{frame} {keys}\n" for frame,keys in prefix+actions)


def lavaridge_trainer_replay(original: str) -> str:
    """Authentic BPEI Gym encounter, derived from the single Z08 replay.

    Navigation is normal joypad input only. The verified trainer dialogue
    precedes a real trainer battle (inBattle becomes 1 at frame 5580).
    """
    events=[]
    for line in original.splitlines():
        fields=line.split()
        if len(fields)!=2:
            raise ValueError("Malformed original GBA joypad event")
        frame,keys=map(int,fields)
        if (frame<1 or not 0<=keys<=1023 or
            (events and frame<=events[-1][0])):
            raise ValueError("Unordered or invalid GBA joypad event")
        events.append((frame,keys))
    prefix=[event for event in events if event[0]<=4200]
    if not prefix or prefix[0]!=(1,0) or prefix[-1]!=(3639,0):
        raise ValueError("Unverified original Lavaridge route anchor")
    actions=[
        (4201,128),(4340,32),(4400,64),(4520,32),
        (4850,16),(4902,64),(4950,0),
        (5400,1),(5412,0),(5520,1),(5532,0),
        (5640,1),(5652,0),(5760,1),(5772,0),
        (5880,1),(5892,0),(6000,1),(6012,0)
    ]
    return "".join(f"{frame} {keys}\n" for frame,keys in prefix+actions)


def count_rgb_differences(a: Image.Image, b: Image.Image) -> int:
    diff = ImageChops.difference(a, b)
    if not diff.getbbox(): return 0
    rgb=memoryview(diff.tobytes())
    return sum(1 for i in range(0,len(rgb),3)
               if rgb[i] or rgb[i+1] or rgb[i+2])


def outside_has_artwork(image: Image.Image) -> bool:
    """Diagnostic only: sampled frame has any non-black pixels outside GBA."""
    width,height=image.size
    left,top=(width-240)//2,(height-160)//2
    areas=((0,0,width,top),(0,top+160,width,height),
           (0,top,left,top+160),(left+240,top,width,top+160))
    return any(image.crop(rect).convert("RGB").getbbox() for rect in areas)


def scan_camera_events(log: str) -> list[dict[str, int]]:
    return [{"frame":int(a), "extended":int(b), "map_index":int(c),
             "registered":int(e)}
            for a,b,c,e in VIEW_PATTERN.findall(log)]


def detect_map_warp_scale_leaks(frames: list[dict]) -> list[int]:
    """A world-to-different-world warp must not zoom a visible old map 4x."""
    worlds=[(i,f["map_index"]) for i,f in enumerate(frames)
            if f["presentation_mode"]==1]
    invalid=set()
    for (start,old),(end,new) in zip(worlds,worlds[1:]):
        if old==new:
            continue
        for frame in frames[start+1:end]:
            if (frame["presentation_mode"]==2
                    and not frame["stock_frame_uniform"]):
                invalid.add(frame["frame"])
    return sorted(invalid)


def detect_first_world_scale_leaks(frames: list[dict]) -> list[int]:
    """A ready player/map emerging from fade must not remain zoomed at 4x.

    No classification is inferred from sprites drawn in a ROM. A stale
    ObjectEvent can also be active during the intro, so both a real player
    and the original overworld callback must be witnessed.
    """
    first_world=next((i for i,f in enumerate(frames)
                      if f["presentation_mode"]==1), None)
    if first_world is None:
        return []
    return [f["frame"] for f in frames[:first_world]
            if f.get("field_player_active") is True
            and f.get("original_field_callback") is True
            and f["presentation_mode"]==2
            and not f["stock_frame_uniform"]]


def detect_nonfield_scene_reentry(frames: list[dict]) -> list[int]:
    """A fixed-screen scene must not briefly resume the old HD field.

    Only an original BPEI callback witness can trigger this check; graphics
    similarity alone must never identify battle/intro callbacks. A verified
    different map or an authentic return to the overworld releases the latch.
    """
    fixed_map=None
    rejected=[]
    for f in frames:
        is_field=f.get("original_field_callback")
        if is_field is None:
            continue  # old diagnostic binaries did not publish a witness
        if is_field or (fixed_map is not None and f["map_index"]!=fixed_map):
            fixed_map=None
        if is_field:
            continue
        if f["presentation_mode"]==2:
            fixed_map=f["map_index"]
        elif f["presentation_mode"]==1 and fixed_map==f["map_index"]:
            rejected.append(f["frame"])
    return rejected


def validate_battle_return(frames: list[dict]) -> list[str]:
    """Prove battle -> original overworld, independent of HD camera lock."""
    active=[i for i,f in enumerate(frames)
            if f.get("original_battle_active") is True]
    if not active:
        return ["missing_authenticated_battle"]
    final=frames[-1]
    if (final.get("original_battle_active") is not False or
        final.get("original_field_callback") is not True):
        return ["original_overworld_not_restored"]
    if not any(f.get("original_battle_active") is False and
               f.get("original_field_callback") is True
               for f in frames[active[0]+1:]):
        return ["missing_battle_to_field_transition"]
    return []


def validate_scene_preset(preset: str | None, frames: list[dict]) -> list[str]:
    """Require the requested original scene, not just matching center pixels.

    These callback addresses are evidence for this exact SHA-1-gated BPEI ROM.
    The renderer itself does not depend on recognizing individual menu types.
    """
    if preset=="intro":
        # A matching 240x160 center alone missed the live title shrinking
        # from fullscreen at frame 214. Require every sampled intro pixel
        # to originate from the original GBA at 4x in the full viewport.
        wrong=[f["frame"] for f in frames if f["presentation_mode"]!=2]
        return [f"intro_not_fullscreen_frame_{wrong[0]}"] if wrong else []
    expected={"borsa":0x081AA855,"squadra":0x081AFCB9,
              "pokenav":0x081C6F09}
    if not preset or preset.rsplit("-",1)[0] not in expected:
        return []
    kind,phase=preset.rsplit("-",1)
    callback=expected[kind]
    has_full=any(f["presentation_mode"]==2 for f in frames)
    has_world=any(f["presentation_mode"]==1 and
                  f.get("original_field_callback") is True for f in frames)
    errors=[]
    if phase=="apertura":
        observed=any(f["presentation_mode"]==2 and
                     f.get("original_callback2")==callback and
                     f.get("original_battle_active") is False for f in frames)
        if not observed:
            errors.append("missing_authenticated_"+kind+"_callback")
    elif phase=="ritorno" and not has_full:
        errors.append("missing_fullscreen_menu_before_return")
    if not has_world and (phase=="ritorno" or kind!="pokenav"):
        errors.append("missing_authenticated_world_camera")
    if phase=="apertura" and frames[-1]["presentation_mode"]!=2:
        errors.append(kind+"_not_fullscreen_at_end")
    if phase=="ritorno" and frames[-1]["presentation_mode"]!=1:
        errors.append("world_not_restored_after_"+kind)
    return errors


def run_capture(executable: Path, common: list[str], output: Path,
                width: int, height: int, start: int, every: int, count: int,
                *, stock: bool, rom: bytes, env: dict[str,str],
                cwd: Path) -> tuple[str,str]:
    command = [str(executable), *common, "--qa-record", str(output),
               "--qa-start", str(start), "--qa-every", str(every),
               "--qa-count", str(count)]
    if not stock:
        command[1:1] = ["--rom", str(ROOT / "Pokemon - Versione Smeraldo.gba")]
    process = subprocess.run(
        command, input=rom if stock else None, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, cwd=cwd, env=env, check=False, timeout=180
    )
    stderr=process.stderr.decode("utf-8","replace")
    stdout=process.stdout.decode("utf-8","replace")
    if process.returncode != 0:
        raise RuntimeError(f"{executable.name} exit {process.returncode}: {stderr[-1200:]}")
    if not re.search(rf"QA_CAPTURE_END recorded={count} expected={count} io_error=0",stderr):
        raise RuntimeError(f"Recording incomplete: {executable.name}: {stderr[-500:]}")
    size=width*height*4*count
    if not output.is_file() or output.stat().st_size!=size:
        raise RuntimeError(f"Raw capture has wrong byte count: {output}")
    return stdout,stderr


def font_for_video() -> ImageFont.ImageFont:
    font = Path(r"C:\Windows\Fonts\segoeuib.ttf")
    if font.is_file(): return ImageFont.truetype(str(font),14)
    return ImageFont.load_default()


def write_preview(ffmpeg: str, stock_raw: Path, hd_raw: Path, output: Path,
                  states: list[dict], start: int, every: int,
                  *, fps: float) -> list[dict]:
    command=[ffmpeg,"-hide_banner","-loglevel","error","-nostdin","-y",
             "-f","rawvideo","-pixel_format","rgb24",
             "-video_size",f"{WIDTH}x{HEIGHT}",
             "-framerate",f"{fps:.9f}","-i","pipe:0",
             "-an","-c:v","libx264","-preset","veryfast","-crf","17",
             "-pix_fmt","yuv420p","-movflags","+faststart",str(output)]
    font=font_for_video()
    data=[]
    with stock_raw.open("rb") as source, hd_raw.open("rb") as target:
        process=subprocess.Popen(command,stdin=subprocess.PIPE,
                                 stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        try:
            for i,state in enumerate(states):
                frame=start+i*every
                orig=source.read(240*160*4)
                wide=target.read(HD_W*HD_H*4)
                if len(orig)!=240*160*4 or len(wide)!=HD_W*HD_H*4:
                    raise RuntimeError(f"Raw recording truncated at {frame}")
                a=Image.frombytes("RGBA",STOCK_SIZE,orig)
                b=Image.frombytes("RGBA",HD_SIZE,wide)
                native,dialogue=compare_images(a,b,state["ui_top"],state["presentation"])
                matched=native==0 and dialogue==0
                original_rgb=a.convert("RGB")
                stock_black=not bool(original_rgb.getbbox())
                stock_uniform=all(lo==hi for lo,hi in original_rgb.getextrema())
                premature_reveal=stock_black and outside_has_artwork(b)
                entry={
                    "frame":frame, "seconds_from_start":round(i*every/GBA_FPS,4),
                    "map_index":state["map_index"],
                    "camera_registered":bool(state["registered"]),
                    "extension_active":bool(state["extended"]),
                    "presentation_mode":state["presentation"],
                    "field_player_active":state.get("field_player"),
                    "original_callback2":state.get("callback2"),
                    "original_field_callback":state.get("original_field_callback"),
                    "original_battle_active":state.get("battle_active"),
                    "full_fixed_scene":state["presentation"]==2,
                    "native_rgb_mismatches":native,
                    "relocated_dialogue_rgb_mismatches":dialogue,
                    "dialogue_original_first_row":state["ui_top"],
                    "offscreen_has_nonblack":outside_has_artwork(b),
                    "stock_frame_fully_black":stock_black,
                    "stock_frame_uniform":stock_uniform,
                    "premature_hd_reveal_during_black_frame":premature_reveal,
                    "stock_raw_sha256":hashlib.sha256(orig).hexdigest(),
                    "hd_raw_sha256":hashlib.sha256(wide).hexdigest()
                }
                data.append(entry)
                composite=Image.new("RGB",(WIDTH,HEIGHT),(20,20,20))
                composite.paste(a.resize(HD_SIZE,Image.Resampling.NEAREST).convert("RGB"),(0,40))
                composite.paste(b.convert("RGB"),(HD_W,40))
                draw=ImageDraw.Draw(composite)
                draw.text((15,8),f"mGBA STOCK ({SCENE_SCALE}x nearest)",font=font,fill=(235,235,235))
                status={0:"NATIVE",1:"WORLD HD",2:f"ORIGINAL FULL {SCENE_SCALE}x"}[state["presentation"]]
                cam=("OK" if state["registered"] else "UNVERIFIED")
                draw.text((HD_W+15,8),f"HD   frame {frame}   map {state['map_index']}   camera {cam}   {status}",
                          font=font,fill=(255,102,0))
                # The video is H.264 for convenient review; only 'data'
                # evaluates exact RGB with no compression.
                assert process.stdin is not None
                process.stdin.write(composite.tobytes())
            assert process.stdin is not None
            process.stdin.close()
            assert process.stderr is not None
            error=process.stderr.read()
            ret=process.wait(timeout=180)
            if ret:
                raise RuntimeError(f"ffmpeg exit {ret}: {error.decode('utf-8','replace')[-900:]}")
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()
    if not output.is_file() or output.stat().st_size == 0:
        raise RuntimeError("No encoded video")
    decoded=subprocess.run([ffmpeg,"-v","error","-nostdin","-i",str(output),
                            "-f","null","-"],capture_output=True,timeout=120)
    if decoded.returncode:
        raise RuntimeError("Encoded video decode failed: " +
                           decoded.stderr.decode("utf-8","replace")[-600:])
    return data


def main(argv: list[str] | None = None) -> int:
    args=parse_args(argv)
    rom_path=ROOT/"Pokemon - Versione Smeraldo.gba"
    rom=read_rom(rom_path)  # full private BPEI SHA-1
    auto_replay=None
    if args.generated_replay=="menu":
        # Original GBA START/release input, no copyrighted content.
        auto_replay="5600 8\n5610 0\n"
    elif args.generated_replay=="intro":
        # Single source of truth for the original boot controller sequence.
        from research.intro_input import events
        auto_replay="".join(f"{frame} {keys}\n" for frame,keys in events())
    elif args.generated_replay and args.generated_replay.startswith("route112-"):
        seed=ROOT/"Salvataggi_privati/zone-seeds/Z08.numel-battle.txt"
        _,scene,phase=args.generated_replay.split("-")
        auto_replay=route112_startmenu_replay(
            seed.read_text(encoding="utf-8"),
            scene=scene,close_menu=phase=="return")
    elif args.generated_replay=="lavaridge-trainer":
        seed=ROOT/"Salvataggi_privati/zone-seeds/Z08.numel-battle.txt"
        auto_replay=lavaridge_trainer_replay(seed.read_text(encoding="utf-8"))
    input_sha=(hashlib.sha256(auto_replay.encode("utf-8")).hexdigest() if auto_replay
               else hashlib.sha256(args.script.read_bytes()).hexdigest() if args.script
               else None)
    save_sha=hashlib.sha256(args.save.read_bytes()).hexdigest() if args.save else None
    path=args.output_dir or (
        ROOT/"local-output/qa-video"/
        f"{args.preset or 'custom'}-{datetime.now().strftime('%Y%m%d-%H%M%S-%f')}"
    )
    path=path.resolve()
    # The recorder refuses a pre-existing folder. No ambiguity between runs.
    path.mkdir(parents=True,exist_ok=False)
    env=os.environ.copy()
    env["SDL_VIDEODRIVER"]="dummy"
    env["SDL_AUDIODRIVER"]="dummy"
    env.pop("SM_LIVE_BG",None)
    env.pop("SM_INPUT_REPLAY_OUTPUT",None)
    env.pop("SM_ZONE_NAV_FILE",None)
    env.pop("SM_AUTO_TARGET",None)
    common=["--frames",str(args.last_frame)]
    if args.save: common.extend(["--save",str(args.save.resolve())])
    fps=GBA_FPS/args.every
    print(f"Capturing frames {args.start_frame}..{args.last_frame}, count={args.count}, {fps:.4f}fps",
          flush=True)
    with tempfile.TemporaryDirectory(dir=path,prefix="scratch-") as temp:
        work=Path(temp)
        if auto_replay:
            script_file=work/"original-joypad-replay.txt"
            script_file.write_text(auto_replay,encoding="utf-8")
            common.extend(["--script",str(script_file)])
        elif args.script:
            common.extend(["--script",str(args.script.resolve())])
        stock,hd=work/"original.rgba",work/"hd.rgba"
        stock_stdout,stock_stderr=run_capture(
            args.stock_bin.resolve(),common,stock,240,160,
            args.start_frame,args.every,args.count,
            stock=True,rom=rom,env=env,cwd=ROOT)
        print("STOCK_CAPTURE_PASS",flush=True)
        hd_stdout,hd_stderr=run_capture(
            args.hd_bin.resolve(),common,hd,HD_W,HD_H,
            args.start_frame,args.every,args.count,
            stock=False,rom=rom,env=env,cwd=ROOT)
        print("HD_CAPTURE_PASS",flush=True)
        (path/"stock.log").write_text(stock_stderr+"\n"+stock_stdout,encoding="utf-8")
        (path/"hd.log").write_text(hd_stderr+"\n"+hd_stdout,encoding="utf-8")
        # All state witnesses are captured once per original emulated frame.
        # Missing callbacks remain unknown (for older QA builds), never guessed.
        states={}
        for (frame,map_idx,reg,ext,score,ui_top,mode,player,
             callback,battle,field_cb,valid_cb) in FRAME_PATTERN.findall(hd_stderr):
            valid=bool(int(valid_cb)) if valid_cb else bool(callback)
            cb=int(callback,16) if callback else None
            is_field=(bool(int(field_cb)) if field_cb else
                      ((cb & ~1)==0x08085E70 if cb is not None else None))
            states[int(frame)]=dict(
                map_index=int(map_idx),registered=int(reg),extended=int(ext),
                score=int(score),ui_top=int(ui_top),
                presentation=int(mode) if mode else (1 if int(ext) else 0),
                field_player=bool(int(player)) if player else None,
                callback2=cb,original_field_callback=is_field if valid else None,
                battle_active=bool(int(battle)) if battle else None)
        frames=[args.start_frame+i*args.every for i in range(args.count)]
        if set(states)!=set(frames):
            raise RuntimeError(f"Missing or duplicate HD state logs: expected {len(frames)}, got {len(states)}")
        try:
            import imageio_ffmpeg
            ffmpeg=imageio_ffmpeg.get_ffmpeg_exe()
        except ImportError as exc:
            raise RuntimeError("Install imageio-ffmpeg==0.8.1 into the project's .venv") from exc
        video=path/"confronto-stock-HD.mp4"
        data=write_preview(ffmpeg,stock,hd,video,
                           [states[f] for f in frames],
                           args.start_frame,args.every,fps=fps)
    if save_sha and hashlib.sha256(args.save.read_bytes()).hexdigest()!=save_sha:
        raise RuntimeError("Source save changed during QA")
    if hashlib.sha256(rom_path.read_bytes()).hexdigest()!=hashlib.sha256(rom).hexdigest():
        raise RuntimeError("Original ROM mutated during QA")
    invalid=[f["frame"] for f in data if f["native_rgb_mismatches"] or
             f["relocated_dialogue_rgb_mismatches"]]
    leaked=[f["frame"] for f in data if f["premature_hd_reveal_during_black_frame"]]
    warp_leaks=detect_map_warp_scale_leaks(data)
    first_world_leaks=detect_first_world_scale_leaks(data) if args.expect_first_world else []
    first_world_missing=bool(args.expect_first_world and not any(
        f["presentation_mode"]==1 and
        f.get("original_field_callback") is True and
        f.get("camera_registered") is True for f in data))
    nonfield_reentry=detect_nonfield_scene_reentry(data)
    battle_samples=sum(f["original_battle_active"] is True for f in data)
    battle_mode_errors=[f["frame"] for f in data
                        if f["original_battle_active"] is True
                        and f["presentation_mode"]!=2]
    battle_missing=bool(args.expect_battle and not battle_samples)
    battle_return_errors=(validate_battle_return(data)
                          if args.expect_battle_return else [])
    preset_scene_errors=validate_scene_preset(args.preset,data)
    modes=[{"frame":f["frame"],"from":prev["presentation_mode"],
            "to":f["presentation_mode"]}
           for prev,f in zip(data,data[1:])
           if prev["presentation_mode"]!=f["presentation_mode"]]
    transitions=[e for e in scan_camera_events(hd_stderr)
                 if args.start_frame<=e["frame"]<=args.last_frame]
    map_changes=[{"frame":int(frame),"group":int(g),"number":int(n)}
                 for g,n,frame in MAP_PATTERN.findall(hd_stderr)
                 if args.start_frame<=int(frame)<=args.last_frame]
    failed=bool(invalid or leaked or warp_leaks or first_world_leaks or
                first_world_missing or nonfield_reentry or battle_mode_errors or battle_missing or
                battle_return_errors or preset_scene_errors)
    summary={
       "status":"MISMATCH" if failed else "PASS",
       "scope":"Independent stock vs HD original center/UI, all sampled frames; not offscreen stock fidelity",
       "preset":args.preset,"start_frame":args.start_frame,
       "end_frame":args.last_frame,"captured_frames":args.count,
       "frame_step":args.every,"encoded_fps":fps,
       "duration_seconds":round(args.count/fps,4),
       "stock_size":list(STOCK_SIZE),"hd_size":list(HD_SIZE),
       "video_file":video.name,"video_bytes":video.stat().st_size,
       "video_sha256":hashlib.sha256(video.read_bytes()).hexdigest(),
       "video_codec":"H.264, lossy, for human QA only",
       "pixel_comparison":f"exact pre-encode RGB: {HD_W*HD_H} fixed-scene pixels; 38400 native center or relocated UI pixels",
       "native_mismatch_frames":invalid,"native_mismatch_count":len(invalid),
       "black_frame_premature_reveal_frames":leaked,
       "map_warp_scale_leak_frames":warp_leaks,
       "first_world_scale_leak_frames":first_world_leaks,
       "first_world_transition_expected":args.expect_first_world,
       "first_world_missing":first_world_missing,
       "battle_transition_expected":args.expect_battle,
       "original_battle_active_samples":battle_samples,
       "battle_presentation_error_frames":battle_mode_errors,
       "battle_flag_missing":battle_missing,
       "battle_return_expected":args.expect_battle_return,
       "battle_return_errors":battle_return_errors,
       "scene_preset_errors":preset_scene_errors,
       "nonfield_scene_reentry_frames":nonfield_reentry,
       "presentation_changes":modes,
       "camera_unregistered_samples":sum(not f["camera_registered"] for f in data),
       "extended_samples":sum(f["extension_active"] for f in data),
       "black_periphery_samples":sum(not f["offscreen_has_nonblack"] for f in data),
       "original_fullscreen_samples":sum(f["full_fixed_scene"] for f in data),
       "view_state_changes":transitions,"map_changes":map_changes,
       "rom_sha1":"1692db322400c3141c5de2db38469913ceb1f4d4",
       "script_sha256":input_sha,"source_save_sha256":save_sha,
       "source_save_unchanged":True,
       "raw_frames_removed":True,
       "is_perimeter_fieldwork":False,
       "limits":["No comparison for HD pixels outside stock GBA window",
                 "Compressed MP4 is not evidence of exact color equality",
                 "Only this original input/state window is covered"]
    }
    (path/"report.json").write_text(json.dumps({"summary":summary,"frames":data},
                                                ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(f"QA_VIDEO_{summary['status']} frames={args.count} native_mismatches={len(invalid)} "
          f"camera_unregistered={summary['camera_unregistered_samples']} "
          f"view_changes={len(transitions)} map_changes={len(map_changes)}",
          flush=True)
    print(f"VIDEO {video}",flush=True)
    print(f"REPORT {path/'report.json'}",flush=True)
    return 1 if failed else 0


if __name__=="__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError,OSError,ValueError,subprocess.TimeoutExpired) as exc:
        print(f"QA_VIDEO_ERROR {exc}",file=sys.stderr,flush=True)
        raise SystemExit(2)
