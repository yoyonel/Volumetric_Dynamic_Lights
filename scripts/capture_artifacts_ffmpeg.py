#!/usr/bin/env python3
"""
Automated artifact capture and detector in Fullscreen mode (no UI/HUD).
Simulates camera movement (forward/backward z/s) and orientation towards cylinders/cones.
Records 1920x1200 screen via ffmpeg at 60 FPS.
"""

import os
import sys
import time
import signal
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np

RECORD_DIR = Path("tests/captures/recorded_frames")
RECORD_DIR.mkdir(parents=True, exist_ok=True)
VIDEO_OUT = Path("tests/captures/artifact_recording.mp4")
GLITCH_OUT_DIR = Path("tests/captures/detected_glitches")
GLITCH_OUT_DIR.mkdir(parents=True, exist_ok=True)

def run_capture(duration_sec=4.0):
    for f in RECORD_DIR.glob("*.png"):
        f.unlink()
    for f in GLITCH_OUT_DIR.glob("*.png"):
        f.unlink()
        
    binary = Path("./build/Volumetric_Dynamic_Lights")
    if not binary.exists():
        print("Binary not found. Run make build first.")
        sys.exit(1)
        
    print("1. Launching Volumetric Dynamic Lights Fullscreen (No UI, No HUD)...")
    env = os.environ.copy()
    env["vblank_mode"] = "0"
    env["__GL_SYNC_TO_VBLANK"] = "0"
    env["mesa_glthread"] = "true"
    
    app_proc = subprocess.Popen([
        str(binary),
        "--fullscreen",
        "--width", "1920", "--height", "1200",
        "--no-ui", "--no-hud",
        "--moving-light", "1",
        "--taa", "2",
        "--blur", "2"
    ], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    
    time.sleep(1.2)
    
    ffmpeg_proc = None
    try:
        win_id_bytes = subprocess.check_output([
            "xdotool", "search", "--onlyvisible", "--name", "Volumetric Dynamic Lights"
        ]).strip()
        win_ids = win_id_bytes.decode("utf-8").split()
        if not win_ids:
            raise RuntimeError("Could not find window ID for Volumetric Dynamic Lights")
        win_id = win_ids[0]
        print(f"   Found Fullscreen Window ID: {win_id}")
        
        w, h = 1920, 1200
        print("2. Starting ffmpeg screen capture at 60 FPS (1920x1200)...")
        ffmpeg_cmd = [
            "ffmpeg", "-y",
            "-f", "x11grab",
            "-draw_mouse", "0",
            "-framerate", "60",
            "-video_size", f"{w}x{h}",
            "-i", ":0.0+0,0",
            "-vf", "format=rgb24",
            str(RECORD_DIR / "frame_%04d.png")
        ]
        ffmpeg_proc = subprocess.Popen(ffmpeg_cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(0.4)
        
        print("3. Simulating orientation towards cylinders + forward/backward movement...")
        subprocess.run(["xdotool", "windowactivate", "--sync", str(win_id)], check=True)
        
        # Center mouse & hold left click to drag camera orientation towards cones
        cx, cy = w // 2, h // 2
        subprocess.run(["xdotool", "mousemove", str(cx), str(cy)], check=True)
        subprocess.run(["xdotool", "mousedown", "1"], check=True)
        
        # Drag right to orient camera directly towards the cones/cylinders
        for dx in range(0, 180, 15):
            subprocess.run(["xdotool", "mousemove", str(cx + dx), str(cy - 20)], check=True)
            time.sleep(0.02)
        subprocess.run(["xdotool", "mouseup", "1"], check=True)
        
        # Now move forward ('z'), oscillate, and move backward ('s')
        start_time = time.time()
        step = 0
        while time.time() - start_time < duration_sec:
            # Advance towards cylinders
            if step < 20:
                subprocess.run(["xdotool", "keydown", "z"], check=False)
            elif step == 20:
                subprocess.run(["xdotool", "keyup", "z"], check=False)
            # Recede from cylinders
            elif 20 < step < 40:
                subprocess.run(["xdotool", "keydown", "s"], check=False)
            elif step == 40:
                subprocess.run(["xdotool", "keyup", "s"], check=False)
            # Small orbit look around cylinders
            else:
                subprocess.run(["xdotool", "mousedown", "1"], check=True)
                cur_x = cx + int(100 * np.sin(step * 0.2))
                cur_y = cy + int(30 * np.cos(step * 0.2))
                subprocess.run(["xdotool", "mousemove", str(cur_x), str(cur_y)], check=True)
                subprocess.run(["xdotool", "mouseup", "1"], check=True)
                
            time.sleep(0.04)
            step += 1
            
        subprocess.run(["xdotool", "keyup", "z"], check=False)
        subprocess.run(["xdotool", "keyup", "s"], check=False)
        
        print("4. Capture complete. Terminating processes...")
        
    finally:
        if ffmpeg_proc:
            ffmpeg_proc.terminate()
            try:
                ffmpeg_proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                ffmpeg_proc.kill()
        app_proc.terminate()
        app_proc.wait()

def analyze_frames():
    frames = sorted(list(RECORD_DIR.glob("frame_*.png")))
    print(f"\n5. Analyzing {len(frames)} recorded frames for artifacts...")
    if len(frames) < 5:
        print("Too few frames captured.")
        return
        
    green_band_frames = []
    glitch_candidates = []
    
    prev_arr = None
    prev_path = None
    
    for i, frame_path in enumerate(frames):
        img = Image.open(frame_path).convert("RGB")
        arr = np.array(img, dtype=np.float32)
        h, w, _ = arr.shape
        
        # 1. Green Band Check anywhere (looking for glClearColor green 0, 64, 0)
        r_chan = arr[:, :, 0]
        g_chan = arr[:, :, 1]
        b_chan = arr[:, :, 2]
        green_mask = (g_chan > 30) & (g_chan < 80) & (r_chan < 10) & (b_chan < 10)
        green_count = np.count_nonzero(green_mask)
        if green_count > 500:
            green_band_frames.append((i, frame_path, green_count))
            img.save(GLITCH_OUT_DIR / f"green_band_frame_{i:04d}.png")
            
        # 2. Polygon glitch detection on cones / cylinders area
        if prev_arr is not None:
            # Region of cylinders
            crop_curr = arr[int(0.1*h):int(0.8*h), int(0.35*w):int(0.95*w)]
            crop_prev = prev_arr[int(0.1*h):int(0.8*h), int(0.35*w):int(0.95*w)]
            
            diff = np.abs(crop_curr - crop_prev)
            high_diff_pixels = np.count_nonzero(diff > 35.0)
            mean_diff = np.mean(diff)
            
            if high_diff_pixels > 1500:
                glitch_candidates.append((i, frame_path, prev_path, high_diff_pixels, mean_diff))
                curr_img = Image.open(frame_path)
                prev_img = Image.open(prev_path)
                w_img, h_img = curr_img.size
                comp = Image.new("RGB", (w_img * 2, h_img))
                comp.paste(prev_img, (0, 0))
                comp.paste(curr_img, (w_img, 0))
                comp.save(GLITCH_OUT_DIR / f"glitch_comparison_frame_{i:04d}.png")
                
        prev_arr = arr
        prev_path = frame_path

    print(f"\n=== Artifact Detection Results ===")
    print(f"Total Frames Analyzed: {len(frames)}")
    print(f"Green Band Occurrences: {len(green_band_frames)}")
    for idx, path, count in green_band_frames[:5]:
        print(f"  ⚡ Frame {idx:04d} ({path.name}): {count} green pixels detected")
        
    print(f"Polygon / Cylinder Glitch Candidates: {len(glitch_candidates)}")
    for idx, path, ppath, count, mean_d in glitch_candidates[:5]:
        print(f"  ⚡ Frame {idx:04d} ({path.name}): {count} glitch pixels (mean Δ = {mean_d:.2f})")
        
    if frames:
        subprocess.run([
            "ffmpeg", "-y",
            "-framerate", "60",
            "-i", str(RECORD_DIR / "frame_%04d.png"),
            "-c:v", "libx264", "-pix_fmt", "yuv420p",
            str(VIDEO_OUT)
        ], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        print(f"\n✓ Saved video capture -> {VIDEO_OUT}")

if __name__ == "__main__":
    duration = 4.0
    if len(sys.argv) > 1:
        duration = float(sys.argv[1])
    run_capture(duration)
    analyze_frames()
