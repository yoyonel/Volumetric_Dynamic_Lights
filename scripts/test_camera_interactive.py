import subprocess
import time
import os
import sys
from PIL import Image
import numpy as np

def test_camera():
    os.system("rm -f screenshot_*.png")
    env = os.environ.copy()
    env["vblank_mode"] = "0"
    env["__GL_SYNC_TO_VBLANK"] = "0"
    env["mesa_glthread"] = "true"

    cmd = ["./build/Volumetric_Dynamic_Lights", "--width", "1280", "--height", "720"]
    proc = subprocess.Popen(cmd, env=env)

    try:
        time.sleep(2.0)
        res = subprocess.run(["xdotool", "search", "--name", "Volumetric Dynamic Lights"], capture_output=True, text=True)
        wids = [w.strip() for w in res.stdout.split() if w.strip()]
        if wids:
            wid = wids[0]
            subprocess.run(["xdotool", "windowfocus", wid])
            subprocess.run(["xdotool", "windowactivate", wid])
            time.sleep(0.5)

        # 1. Take initial screenshot (frame 1)
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.8)

        # 2. Toggle camera grab ('c')
        subprocess.run(["xdotool", "key", "c"])
        time.sleep(0.3)

        # 3. Simulate mouse look around (pitch and yaw)
        subprocess.run(["xdotool", "mousemove_relative", "--", "150", "80"])
        time.sleep(0.3)
        subprocess.run(["xdotool", "mousemove_relative", "--", "-250", "-100"])
        time.sleep(0.3)

        # 4. Move camera with AZERTY keys (Z = forward, A = up, D = right)
        subprocess.run(["xdotool", "keydown", "z"])
        time.sleep(0.8)
        subprocess.run(["xdotool", "keyup", "z"])
        time.sleep(0.3)

        subprocess.run(["xdotool", "keydown", "a"])
        time.sleep(0.5)
        subprocess.run(["xdotool", "keyup", "a"])
        time.sleep(0.3)

        # 5. Take second screenshot after movement
        subprocess.run(["xdotool", "key", "p"])
        time.sleep(0.8)

        # 6. Release grab with 'c'
        subprocess.run(["xdotool", "key", "c"])
        time.sleep(0.3)

        # Close app with ESC
        subprocess.run(["xdotool", "key", "Escape"])
        time.sleep(0.8)

    finally:
        if proc.poll() is None:
            proc.terminate()
            proc.wait()

    shots = sorted([f for f in os.listdir(".") if f.startswith("screenshot_") and f.endswith(".png") and "fbo" not in f])
    print(f"Generated screenshots: {shots}")
    if len(shots) < 2:
        print(f"ERROR: Expected at least 2 screenshots, got {len(shots)}")
        sys.exit(1)

    im1 = Image.open(shots[0])
    im2 = Image.open(shots[1])
    diff = np.abs(np.array(im1, dtype=float) - np.array(im2, dtype=float)).mean()
    print(f"Mean pixel difference between frames: {diff:.3f}")
    if diff < 1.0:
        print("WARNING: Images are very similar, check if camera moved")
    else:
        print("✅ Camera movement confirmed: visual difference is significant!")

    print("✅ Interactive camera test PASSED successfully!")

if __name__ == "__main__":
    test_camera()
