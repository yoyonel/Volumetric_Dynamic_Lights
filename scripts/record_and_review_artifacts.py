#!/usr/bin/env python3
"""
Interactive Artifact Recording & Frame-by-Frame Review Tool.

Phase 1 (Record): Launches Volumetric_Dynamic_Lights with background 60 FPS ffmpeg capture.
                 Supports Gallium HUD, Gamemode, and custom res-div arguments.
                 User reproduces the target visual bugs interactively, then exits with ESC.
Phase 2 (Review): Launches MPV with custom frame-stepping & artifact tagging hotkeys.
                 User browses frame-by-frame (Left/Right, ,/.) and tags artifacts with 'a' or 's'.
                 Tagged frames are saved as lossless PNGs in tests/captures/curated_artifacts/.
"""

import os
import sys
import time
import signal
import subprocess
import shutil
import re
from pathlib import Path

CAPTURE_DIR = Path("tests/captures")
CAPTURE_DIR.mkdir(parents=True, exist_ok=True)
CURATED_DIR = CAPTURE_DIR / "curated_artifacts"
CURATED_DIR.mkdir(parents=True, exist_ok=True)
RECORDING_PATH = CAPTURE_DIR / "interactive_session.mp4"
MPV_INPUT_CONF = CAPTURE_DIR / "mpv_review_input.conf"

def get_screen_resolution():
    try:
        out = subprocess.check_output(["xdpyinfo"]).decode("utf-8")
        match = re.search(r"dimensions:\s+(\d+)x(\d+)\s+pixels", out)
        if match:
            return int(match.group(1)), int(match.group(2))
    except Exception:
        pass
    return 1920, 1200

def create_mpv_config():
    conf_content = """
# Frame-by-frame navigation
RIGHT frame-step
LEFT frame-back-step
. frame-step
, frame-back-step
SPACE cycle pause

# Tag and export artifact frame
a screenshot
s screenshot
A screenshot
S screenshot
ENTER screenshot

# Speed & seeking
UP seek 5
DOWN seek -5
[ multiply speed 0.5
] multiply speed 2.0
BS set speed 1.0

# Exit reviewer
q quit
Q quit
ESC quit
"""
    with open(MPV_INPUT_CONF, "w") as f:
        f.write(conf_content.strip() + "\n")

def record_session(app_args, use_gamemode=False):
    binary = Path("./build/Volumetric_Dynamic_Lights")
    if not binary.exists():
        print("Building project binary...")
        subprocess.run(["make", "build"], check=True)

    w, h = get_screen_resolution()
    print(f"\n============================================================")
    print(f"  PHASE 1: RECORD INTERACTIVE SESSION ({w}x{h} @ 60 FPS)   ")
    print(f"============================================================")
    print("Instructions:")
    print(" - The application will open.")
    print(" - Move camera, observe and reproduce the target visual artefacts.")
    print(" - When finished, close the window or press ESC.")
    print("============================================================\n")

    # Start ffmpeg capture
    ffmpeg_cmd = [
        "ffmpeg", "-y",
        "-f", "x11grab",
        "-draw_mouse", "0",
        "-framerate", "60",
        "-video_size", f"{w}x{h}",
        "-i", ":0.0+0,0",
        "-c:v", "libx264",
        "-preset", "ultrafast",
        "-crf", "15",
        "-pix_fmt", "yuv420p",
        str(RECORDING_PATH)
    ]
    
    print("-> Starting ffmpeg background capture...")
    ffmpeg_proc = subprocess.Popen(ffmpeg_cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(0.5)

    env = os.environ.copy()
    env.setdefault("vblank_mode", "0")
    env.setdefault("__GL_SYNC_TO_VBLANK", "0")
    env.setdefault("mesa_glthread", "true")

    cmd = []
    if use_gamemode and shutil.which("gamemoderun"):
        cmd.append("gamemoderun")
    cmd.append(str(binary))
    cmd.extend(app_args)

    print(f"-> Launching application: {' '.join(cmd)}")
    
    try:
        app_proc = subprocess.Popen(cmd, env=env)
        app_proc.wait()
    except KeyboardInterrupt:
        print("\nInterrupted by user.")
        if app_proc.poll() is None:
            app_proc.terminate()
            app_proc.wait()
    finally:
        print("-> Stopping ffmpeg recording...")
        if ffmpeg_proc.poll() is None:
            ffmpeg_proc.send_signal(signal.SIGINT)
            try:
                ffmpeg_proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                ffmpeg_proc.kill()

    print(f"✓ Video recording saved -> {RECORDING_PATH}\n")

def review_session():
    if not RECORDING_PATH.exists() or RECORDING_PATH.stat().st_size == 0:
        print(f"Error: Recording {RECORDING_PATH} not found.")
        sys.exit(1)

    create_mpv_config()
    
    print(f"\n============================================================")
    print(f"  PHASE 2: FRAME-BY-FRAME REVIEW & ARTIFACT TAGGING (MPV)  ")
    print(f"============================================================")
    print("Review Keybindings in MPV:")
    print("  [.] or [Right Arrow] : Step 1 frame forward")
    print("  [,] or [Left Arrow]  : Step 1 frame backward")
    print("  [Space]              : Pause / Play")
    print("  [a] or [s] or [Enter]: TAG / SAVE current frame as ARTIFACT")
    print("  [q] or [ESC]         : Finish and quit review")
    print(f"Target folder: {CURATED_DIR}")
    print("============================================================\n")

    mpv_cmd = [
        "mpv",
        "--pause",
        f"--input-conf={MPV_INPUT_CONF}",
        f"--screenshot-directory={CURATED_DIR}",
        "--screenshot-format=png",
        "--screenshot-template=artifact_frame_%04n",
        "--osd-msg1=Frame: ${estimated-frame-number} / ${estimated-frame-count} | Time: ${time-pos} | [a/s]: Tag Artifact",
        str(RECORDING_PATH)
    ]

    subprocess.run(mpv_cmd)

    saved_artifacts = sorted(list(CURATED_DIR.glob("*.png")))
    print(f"\n=== Curated Artifacts Base ===")
    print(f"Total artifact frames saved: {len(saved_artifacts)}")
    for p in saved_artifacts:
        print(f"  📸 {p.name} ({p})")
    print(f"Saved in: {CURATED_DIR.resolve()}\n")

def main():
    raw_args = sys.argv[1:]
    
    if "--review-only" in raw_args:
        review_session()
        return

    use_gamemode = False
    app_args = []
    
    for arg in raw_args:
        if arg == "--gamemode":
            use_gamemode = True
        elif arg == "--fast":
            app_args.extend(["--res-div", "4", "--fullscreen", "--width", "1920", "--height", "1200"])
        else:
            app_args.append(arg)

    if not app_args:
        app_args = [
            "--fullscreen",
            "--width", "1920", "--height", "1200",
            "--moving-light", "1",
            "--taa", "2",
            "--blur", "2"
        ]

    record_session(app_args, use_gamemode=use_gamemode)
    review_session()

if __name__ == "__main__":
    main()
