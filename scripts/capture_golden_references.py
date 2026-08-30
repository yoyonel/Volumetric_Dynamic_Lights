#!/usr/bin/env python3
"""
Generate and update official Golden Reference frames in tests/golden/.
Captures deterministic static and animated configurations.
"""

import sys
import subprocess
from pathlib import Path

OUT_DIR = Path("tests/golden")
OUT_DIR.mkdir(parents=True, exist_ok=True)
BINARY = Path("./build/Volumetric_Dynamic_Lights")

def capture(cmd_args, output_path, desc):
    print(f"Capturing [{desc}] -> {output_path}...")
    full_cmd = [str(BINARY)] + cmd_args + ["--dump-frame", str(output_path)]
    subprocess.run(full_cmd, check=True, stdout=subprocess.DEVNULL)
    print(f"  ✓ Saved {output_path}")

def main():
    if not BINARY.exists():
        print(f"Error: Binary {BINARY} not found. Run make first.")
        sys.exit(1)
        
    print("=== Capturing Official Golden Reference Frames ===\n")
    
    # 1. Static Windowed (1280x720, res-div 2)
    capture([
        "--width", "1280", "--height", "720",
        "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "10"
    ], OUT_DIR / "golden_windowed_1280x720.png", "1. Static Windowed (1280x720)")

    # 2. Static Fullscreen (1920x1200, res-div 2)
    capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "10"
    ], OUT_DIR / "golden_fullscreen_1920x1200.png", "2. Static Fullscreen (1920x1200)")

    # 3. Animated Moving Light + Shadow Invalidation (1920x1200, res-div 2, Frame 60)
    capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "60"
    ], OUT_DIR / "golden_anim_moving_light_1920x1200.png", "3. Animated Moving Light (Frame 60)")

    # 4. Animated Moving Light + TAA Accumulation + Bilateral Blur (1920x1200, res-div 2, Frame 60)
    capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "2", "--blur", "2", "--bench", "60"
    ], OUT_DIR / "golden_anim_taa_blur_1920x1200.png", "4. Animated + TAA + Bilateral Blur (Frame 60)")

    # 5. Animated Fast Quarter-Res + Moving Light + TAA + Blur (1920x1200, res-div 4, Frame 60)
    capture([
        "--fullscreen", "--width", "1920", "--height", "1200", "--res-div", "4",
        "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "2", "--blur", "2", "--bench", "60"
    ], OUT_DIR / "golden_anim_fast_div4_1920x1200.png", "5. Animated Quarter-Res Fast Mode (Frame 60)")

    print("\n🎉 All 5 golden reference frames captured successfully in tests/golden/")

if __name__ == "__main__":
    main()
