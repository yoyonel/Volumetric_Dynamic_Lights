#!/usr/bin/env python3
"""
Stress test for Fullscreen <-> Windowed toggles with Golden Reference Frame Verification.
"""

import sys
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np

GOLDEN_DIR = Path("tests/golden")
REF_WINDOWED = GOLDEN_DIR / "golden_windowed_1280x720.png"
REF_FULLSCREEN = GOLDEN_DIR / "golden_fullscreen_1920x1200.png"
REF_FAST = GOLDEN_DIR / "golden_fast_1920x1200_div4.png"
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
        
    print("=== Golden Reference Test for all targets (run, run-fs, run-fast) ===")
    
    # 1. Target: run (Windowed 1280x720, res-div 2)
    dump_win = TMP_DIR / "test_windowed.png"
    print("\n[Target: run] Verifying Windowed Mode (1280x720, res-div 2)...")
    subprocess.run([
        str(binary), "--width", "1280", "--height", "720",
        "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "5", "--dump-frame", str(dump_win)
    ], check=True, stdout=subprocess.DEVNULL)
    
    ok, msg = compare_images(dump_win, REF_WINDOWED, tolerance_mse=1.0)
    generate_diff(dump_win, REF_WINDOWED, TMP_DIR / "diff_windowed.png", TMP_DIR / "compare_windowed.png")
    if not ok:
        print(f"❌ Target 'run' FAILED: {msg}")
        sys.exit(1)
    print(f"✓ Target 'run': {msg}")
    
    # 2. Target: run-fs (Fullscreen 1920x1200, res-div 2)
    dump_fs = TMP_DIR / "test_fullscreen.png"
    print("\n[Target: run-fs] Verifying Fullscreen Mode (1920x1200, res-div 2)...")
    subprocess.run([
        str(binary), "--fullscreen", "--width", "1920", "--height", "1200",
        "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "5", "--dump-frame", str(dump_fs)
    ], check=True, stdout=subprocess.DEVNULL)
    
    ok, msg = compare_images(dump_fs, REF_FULLSCREEN, tolerance_mse=1.0)
    generate_diff(dump_fs, REF_FULLSCREEN, TMP_DIR / "diff_fullscreen.png", TMP_DIR / "compare_fullscreen.png")
    if not ok:
        print(f"❌ Target 'run-fs' FAILED: {msg}")
        sys.exit(1)
    print(f"✓ Target 'run-fs': {msg}")

    # 3. Target: run-fast (Fullscreen 1920x1200, res-div 4)
    dump_fast = TMP_DIR / "test_fast.png"
    print("\n[Target: run-fast] Verifying Fast Fullscreen Mode (1920x1200, res-div 4)...")
    subprocess.run([
        str(binary), "--fullscreen", "--width", "1920", "--height", "1200", "--res-div", "4",
        "--moving-light", "0", "--noise", "0", "--no-ui", "--no-hud",
        "--taa", "0", "--blur", "0", "--bench", "5", "--dump-frame", str(dump_fast)
    ], check=True, stdout=subprocess.DEVNULL)
    
    ok, msg = compare_images(dump_fast, REF_FAST, tolerance_mse=1.0)
    generate_diff(dump_fast, REF_FAST, TMP_DIR / "diff_fast.png", TMP_DIR / "compare_fast.png")
    if not ok:
        print(f"❌ Target 'run-fast' FAILED: {msg}")
        sys.exit(1)
    print(f"✓ Target 'run-fast': {msg}")
    
    print("\n🎉 ALL TARGETS (run, run-fs, run-fast) PASSED GOLDEN VERIFICATION (MSE <= 1.0)!")
    sys.exit(0)

if __name__ == "__main__":
    run_test()
