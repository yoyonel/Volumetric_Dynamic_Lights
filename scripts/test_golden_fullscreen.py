#!/usr/bin/env python3
"""
Golden Reference Frame Verification Test for Window <-> Fullscreen Toggling.
Captures actual X11 window frames across mode switches and computes visual metrics.
"""

import os
import sys
import time
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np

WINDOW_NAME = "Volumetric Dynamic Lights"
CAPTURES_DIR = Path("tests/captures")
CAPTURES_DIR.mkdir(parents=True, exist_ok=True)

def find_window_id():
    for _ in range(30):
        try:
            res = subprocess.run(["xdotool", "search", "--name", WINDOW_NAME], capture_output=True, text=True)
            wids = [w.strip() for w in res.stdout.split() if w.strip()]
            if wids:
                return wids[0]
        except Exception:
            pass
        time.sleep(0.2)
    return None

def capture_window(wid, output_path):
    p1 = subprocess.Popen(["/usr/bin/xwd", "-id", str(wid)], stdout=subprocess.PIPE)
    p2 = subprocess.Popen(["/usr/bin/xwdtopnm"], stdin=p1.stdout, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    p1.stdout.close()
    subprocess.run(["/home/linuxbrew/.linuxbrew/bin/convert", "-", str(output_path)], stdin=p2.stdout, check=True)
    p2.stdout.close()
    p2.wait()
    p1.wait()

def analyze_image(path):
    img = Image.open(path).convert("RGB")
    arr = np.array(img, dtype=np.float32)
    mean_val = float(np.mean(arr))
    min_val = float(np.min(arr))
    max_val = float(np.max(arr))
    w, h = img.size
    
    top_half = np.mean(arr[:h//2, :, :])
    bot_half = np.mean(arr[h//2:, :, :])
    
    return {
        "size": (w, h),
        "mean": mean_val,
        "min": min_val,
        "max": max_val,
        "top_mean": top_half,
        "bot_mean": bot_half,
        "split_ratio": abs(top_half - bot_half) / (mean_val + 1e-5)
    }

def main():
    binary = Path("./build/Volumetric_Dynamic_Lights")
    if not binary.exists():
        print(f"Binary {binary} not found!")
        sys.exit(1)

    print("=== Launching App for Golden Frame Analysis ===")
    env = os.environ.copy()
    env["vblank_mode"] = "0"
    env["__GL_SYNC_TO_VBLANK"] = "0"
    
    proc = subprocess.Popen([str(binary)], env=env)
    
    try:
        wid = find_window_id()
        if not wid:
            print("FATAL: Could not find window!")
            proc.kill()
            sys.exit(1)
        
        subprocess.run(["xdotool", "windowfocus", wid])
        subprocess.run(["xdotool", "windowactivate", wid])
        time.sleep(2.0)
        
        # 1. Capture Initial Windowed Frame
        p_init = CAPTURES_DIR / "01_initial_windowed.png"
        capture_window(wid, p_init)
        info1 = analyze_image(p_init)
        print(f"[1/3] Initial Windowed: size={info1['size']}, mean={info1['mean']:.1f}, split_ratio={info1['split_ratio']:.2f}")
        
        # 2. Toggle to Fullscreen
        print("Toggling to Fullscreen...")
        subprocess.run(["xdotool", "key", "f"])
        time.sleep(2.0)
        
        wid_fs = find_window_id() or wid
        p_fs = CAPTURES_DIR / "02_fullscreen.png"
        capture_window(wid_fs, p_fs)
        info2 = analyze_image(p_fs)
        print(f"[2/3] Fullscreen: size={info2['size']}, mean={info2['mean']:.1f}, split_ratio={info2['split_ratio']:.2f}")
        
        # 3. Toggle back to Windowed
        print("Toggling back to Windowed...")
        subprocess.run(["xdotool", "key", "f"])
        time.sleep(2.0)
        
        wid_win = find_window_id() or wid_fs
        p_restored = CAPTURES_DIR / "03_restored_windowed.png"
        capture_window(wid_win, p_restored)
        info3 = analyze_image(p_restored)
        print(f"[3/3] Restored Windowed: size={info3['size']}, mean={info3['mean']:.1f}, split_ratio={info3['split_ratio']:.2f}")
        
        # Validation checks
        print("\n=== Validation Results ===")
        failed = False
        
        if info1["mean"] < 10.0:
            print("FAIL: Initial windowed frame is black!")
            failed = True
        if info2["mean"] < 10.0:
            print("FAIL: Fullscreen frame is black!")
            failed = True
        if info3["mean"] < 10.0:
            print("FAIL: Restored windowed frame is black!")
            failed = True
            
        if info3["size"] != info1["size"]:
            print(f"FAIL: Restored window size {info3['size']} differs from initial size {info1['size']}!")
            failed = True
            
        if not failed:
            print("SUCCESS: All frame validations passed!")
            sys.exit(0)
        else:
            print("FAILED: Visual regressions detected.")
            sys.exit(1)
            
    finally:
        subprocess.run(["xdotool", "key", "Escape"])
        time.sleep(0.5)
        if proc.poll() is None:
            proc.kill()

if __name__ == "__main__":
    main()
