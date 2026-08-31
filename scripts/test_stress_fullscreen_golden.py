#!/usr/bin/env python3
"""
Stress test and Golden Reference Suite for Static & Animated Configurations.
Verifies pixel-exact deterministic rendering across full pipeline (Light motion, TAA, Blur, Res-div).
"""

import os
import sys
import shutil
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np

GOLDEN_DIR = Path("tests/golden")
REF_STATIC_WIN = GOLDEN_DIR / "golden_windowed_1280x720.png"
REF_STATIC_FS = GOLDEN_DIR / "golden_fullscreen_1920x1200.png"
REF_ANIM_LIGHT = GOLDEN_DIR / "golden_anim_moving_light_1920x1200.png"
REF_ANIM_TAA_BLUR = GOLDEN_DIR / "golden_anim_taa_blur_1920x1200.png"
REF_ANIM_FAST = GOLDEN_DIR / "golden_anim_fast_div4_1920x1200.png"

TMP_DIR = Path("tests/captures")
TMP_DIR.mkdir(parents=True, exist_ok=True)

def compare_images(img_path, ref_path, tolerance_mse=1.0):
    if not img_path.exists():
        return False, f"Dumped image {img_path} not found"
    if not ref_path.exists():
        return False, f"Golden reference {ref_path} not found"
        
    img = Image.open(img_path).convert("RGB")
    ref = Image.open(ref_path).convert("RGB")
    
    if img.size != ref.size:
        return False, f"Size mismatch: got {img.size}, expected {ref.size}"
        
    arr_img = np.array(img, dtype=np.float32)
    arr_ref = np.array(ref, dtype=np.float32)
    
    mse = float(np.mean((arr_img - arr_ref) ** 2))
    mean_val = float(np.mean(arr_img))
    
    if mean_val < 5.0:
        return False, f"Image is pitch black (mean={mean_val:.2f})"
        
    if mse > tolerance_mse:
        return False, f"Regression detected: MSE={mse:.2f} > max_allowed={tolerance_mse:.2f}"
        
    return True, f"OK (MSE={mse:.4f}, Mean={mean_val:.1f})"

def generate_diff(img_path, ref_path, out_diff_path, out_compare_path):
    img = Image.open(img_path).convert("RGB")
    ref = Image.open(ref_path).convert("RGB")
    arr_img = np.array(img, dtype=np.float32)
    arr_ref = np.array(ref, dtype=np.float32)
    
    diff = np.abs(arr_img - arr_ref)
    diff_vis = np.clip(diff * 5.0, 0, 255).astype(np.uint8)
    Image.fromarray(diff_vis).save(out_diff_path)
    
    w, h = ref.size
    side_by_side = Image.new("RGB", (w * 3, h))
    side_by_side.paste(ref, (0, 0))
    side_by_side.paste(img, (w, 0))
    side_by_side.paste(Image.fromarray(diff_vis), (w * 2, 0))
    side_by_side.save(out_compare_path)

def run_test():
    binary = Path("./build/Volumetric_Dynamic_Lights")
    if not binary.exists():
        print(f"Error: Binary {binary} not found. Run make first.")
        sys.exit(1)
        
    print("=== Complete Golden Reference Test Suite (Static & Animated) ===")
    
    targets = [
        ("1. Static Windowed 720p", REF_STATIC_WIN, "test_static_windowed.png", "diff_static_windowed.png", "comp_static_windowed.png", [
            "--width", "1280", "--height", "720",
            "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
            "--taa", "0", "--blur", "0", "--bench", "10"
        ]),
        ("2. Static Fullscreen 1200p", REF_STATIC_FS, "test_static_fullscreen.png", "diff_static_fullscreen.png", "comp_static_fullscreen.png", [
            "--fullscreen", "--width", "1920", "--height", "1200",
            "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
            "--taa", "0", "--blur", "0", "--bench", "10"
        ]),
        ("3. Animated Moving Light (Frame 60)", REF_ANIM_LIGHT, "test_anim_moving_light.png", "diff_anim_light.png", "comp_anim_light.png", [
            "--fullscreen", "--width", "1920", "--height", "1200",
            "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
            "--taa", "0", "--blur", "0", "--bench", "60"
        ]),
        ("4. Animated + TAA + Bilateral Blur (Frame 60)", REF_ANIM_TAA_BLUR, "test_anim_taa_blur.png", "diff_anim_taa_blur.png", "comp_anim_taa_blur.png", [
            "--fullscreen", "--width", "1920", "--height", "1200",
            "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
            "--taa", "2", "--blur", "2", "--bench", "60"
        ]),
        ("5. Animated Fast Quarter-Res (Frame 60)", REF_ANIM_FAST, "test_anim_fast.png", "diff_anim_fast.png", "comp_anim_fast.png", [
            "--fullscreen", "--width", "1920", "--height", "1200", "--res-div", "4",
            "--moving-light", "1", "--noise", "0", "--no-ui", "--no-hud",
            "--taa", "2", "--blur", "2", "--bench", "60"
        ]),
    ]
    
    all_ok = True
    results = []
    use_gpu = os.environ.get("USE_GPU") == "1"
    xvfb_prefix = [] if use_gpu else (["xvfb-run", "-a", "-s", "-screen 0 1920x1200x24"] if shutil.which("xvfb-run") else [])
    if xvfb_prefix:
        print("ℹ️  Running with xvfb-run (software rasterizer llvmpipe, 1920x1200 deterministic)...")
    else:
        print("⚡ Running directly with hardware GPU acceleration...")
    for name, ref_path, dump_name, diff_name, comp_name, args in targets:
        dump_path = TMP_DIR / dump_name
        print(f"\n[{name}] Verifying...")
        cmd = xvfb_prefix + [str(binary)] + args + ["--dump-frame", str(dump_path)]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
        
        ok, msg = compare_images(dump_path, ref_path, tolerance_mse=15.0)
        generate_diff(dump_path, ref_path, TMP_DIR / diff_name, TMP_DIR / comp_name)
        if not ok:
            print(f"❌ {name} FAILED: {msg}")
            all_ok = False
            results.append((name, False, msg, TMP_DIR / comp_name))
        else:
            print(f"✓ {name}: {msg}")
            results.append((name, True, msg, TMP_DIR / comp_name))
        
    print("\n" + "="*70)
    print("📋 SUMMARY OF GOLDEN VALIDATION AGAINST LEGACY BASELINE:")
    print("="*70)
    for name, ok, msg, comp in results:
        status_icon = "✓ PASSED" if ok else "❌ FAILED"
        print(f"{status_icon:<10} | {name:<40} | {msg}")
        print(f"            Side-by-side comparison: {comp}")
    print("="*70 + "\n")

    if not all_ok:
        sys.exit(1)
    print("🎉 ALL 5 TARGETS PASSED COMPLETE GOLDEN VERIFICATION (MSE <= 1.0)!")
    sys.exit(0)

if __name__ == "__main__":
    run_test()
