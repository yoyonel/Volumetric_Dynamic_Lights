#!/usr/bin/env python3
"""
Generate official documentation and PR showcase screenshots.
Captures deterministic 1920x1200 and 1280x720 frames using xvfb-run -a.
"""

import sys
import time
import subprocess
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import numpy as np

DOCS_IMG_DIR = Path("docs/images")
DOCS_IMG_DIR.mkdir(parents=True, exist_ok=True)
BINARY = Path("./build/Volumetric_Dynamic_Lights")

def run_capture(args, out_path, desc):
    print(f"Capturing: {desc} -> {out_path}")
    xvfb_cmd = ["xvfb-run", "-a", "-s", "-screen 0 1920x1200x24", str(BINARY)] + args + ["--dump-frame", str(out_path)]
    subprocess.run(xvfb_cmd, check=True)
    time.sleep(0.5)
    print(f"  ✓ Saved {out_path}")

def generate_golden_comparison_panel(test_img_path, golden_img_path, out_path):
    print(f"Generating Golden Comparison Panel -> {out_path}")
    img_test = Image.open(test_img_path).convert("RGB")
    img_gold = Image.open(golden_img_path).convert("RGB")
    
    arr_test = np.array(img_test, dtype=np.float32)
    arr_gold = np.array(img_gold, dtype=np.float32)
    
    diff = np.abs(arr_test - arr_gold)
    diff_vis = np.clip(diff * 10.0, 0, 255).astype(np.uint8)
    img_diff = Image.fromarray(diff_vis)
    
    w, h = img_test.size
    panel = Image.new("RGB", (w * 3, h))
    panel.paste(img_test, (0, 0))
    panel.paste(img_gold, (w, 0))
    panel.paste(img_diff, (w * 2, 0))
    
    # Scale width to 1920
    target_w = 1920
    target_h = int(h * (target_w / (w * 3)))
    panel_resized = panel.resize((target_w, target_h), Image.Resampling.LANCZOS)
    panel_resized.save(out_path)
    print(f"  ✓ Saved comparison panel: {out_path}")

def main():
    if not BINARY.exists():
        print(f"Binary {BINARY} not found. Build first.")
        sys.exit(1)

    # 1. Hero Volumetric Scattering (Static Fullscreen 1920x1200)
    run_capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--bench", "30", "--no-ui", "--no-hud", "--taa", "2", "--blur", "2"
    ], DOCS_IMG_DIR / "01_volumetric_scattering_hero.png", "1. Hero Volumetric Scattering")

    # 2. ImGui Controls and Telemetry HUD Overlay (1920x1200)
    run_capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--bench", "30", "--ui", "1", "--hud", "1", "--taa", "2", "--blur", "2"
    ], DOCS_IMG_DIR / "02_imgui_controls_telemetry.png", "2. ImGui Controls and Telemetry HUD")

    # 3. Dynamic Animated Moving Light (Frame 60)
    run_capture([
        "--fullscreen", "--width", "1920", "--height", "1200",
        "--bench", "60", "--moving-light", "1", "--no-ui", "--no-hud", "--taa", "2", "--blur", "2"
    ], DOCS_IMG_DIR / "03_animated_moving_light.png", "3. Animated Moving Light Dynamics")

    # 4. Fast Quarter-Res Mode with TAA Reprojection & Bilateral Blur (res-div=4, Frame 60)
    run_capture([
        "--fullscreen", "--width", "1920", "--height", "1200", "--res-div", "4",
        "--bench", "60", "--moving-light", "1", "--no-ui", "--no-hud", "--taa", "2", "--blur", "2"
    ], DOCS_IMG_DIR / "04_fast_quarter_res_taa.png", "4. Fast Quarter-Res TAA Mode")

    # 5. Visual Golden Reference Regression Verification Panel
    generate_golden_comparison_panel(
        DOCS_IMG_DIR / "03_animated_moving_light.png",
        "tests/golden/golden_anim_moving_light_1920x1200.png",
        DOCS_IMG_DIR / "05_visual_regression_golden_validation.png"
    )

    print("\n🎉 All showcase screenshots generated successfully in docs/images/")

if __name__ == "__main__":
    main()
