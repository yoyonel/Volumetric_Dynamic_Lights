#!/usr/bin/env python3
import os
import sys
import time
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np

WINDOW_NAME = "Volumetric Dynamic Lights"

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

def analyze(path):
    img = Image.open(path).convert("RGB")
    arr = np.array(img, dtype=np.float32)
    return {
        "size": img.size,
        "mean": float(np.mean(arr)),
        "min": float(np.min(arr)),
        "max": float(np.max(arr))
    }

def main():
    binary = Path("./build/Volumetric_Dynamic_Lights")
    if not binary.exists():
        print(f"Error: Binary {binary} not found.")
        sys.exit(1)

    print("=== Launching in Fullscreen ===")
    env = os.environ.copy()
    env["vblank_mode"] = "0"
    env["__GL_SYNC_TO_VBLANK"] = "0"
    
    proc = subprocess.Popen([str(binary), "--fullscreen"], env=env)
    
    try:
        wid = find_window_id()
        if not wid:
            print("FATAL: Could not find window!")
            proc.kill()
            sys.exit(1)
        
        subprocess.run(["xdotool", "windowfocus", wid])
        subprocess.run(["xdotool", "windowactivate", wid])
        time.sleep(1.8)
        
        # 1. State 1: Fullscreen
        print("\n--- Step 1: Initial Fullscreen ---")
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.8)
        
        # 2. State 2: Toggle to Windowed
        print("\n--- Step 2: Fullscreen -> Windowed ---")
        subprocess.run(["xdotool", "key", "F11"])
        time.sleep(1.0)
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.5)
        
        # 3. State 3: Toggle back to Fullscreen
        print("\n--- Step 3: Windowed -> Fullscreen ---")
        subprocess.run(["xdotool", "key", "F11"])
        time.sleep(1.0)
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.5)

        # 4. State 4: Toggle back to Windowed
        print("\n--- Step 4: Fullscreen -> Windowed (2nd cycle) ---")
        subprocess.run(["xdotool", "key", "F11"])
        time.sleep(1.0)
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.5)

        # 5. State 5: Toggle back to Fullscreen
        print("\n--- Step 5: Windowed -> Fullscreen (2nd cycle) ---")
        subprocess.run(["xdotool", "key", "F11"])
        time.sleep(1.0)
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.5)
        
    finally:
        subprocess.run(["xdotool", "key", "Escape"])
        time.sleep(0.5)
        if proc.poll() is None:
            proc.kill()

    print("\n=== Image Analysis ===")
    for i in range(1, 6):
        p = Path(f"screenshot_{i:03d}.png")
        if p.exists():
            stats = analyze(p)
            print(f"[{p.name}] res={stats['size']} mean_intensity={stats['mean']:.2f} (min={stats['min']:.0f}, max={stats['max']:.0f})")
            if stats['mean'] < 5.0:
                print(f"  --> FAILURE: Image {p.name} is black / empty!")
            else:
                print(f"  --> PASS: Render buffer valid!")

if __name__ == "__main__":
    main()
