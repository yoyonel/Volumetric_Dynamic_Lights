#!/usr/bin/env python3
import subprocess
import re
import os
import sys
from pathlib import Path

ENV_PERF = {
    **os.environ,
    "vblank_mode": "0",
    "__GL_SYNC_TO_VBLANK": "0",
    "mesa_glthread": "true"
}

BIN_BASELINE = Path("/tmp/bench_compare/before_rearch/build/Volumetric_Dynamic_Lights")
CWD_BASELINE = Path("/tmp/bench_compare/before_rearch/build")

BIN_CURRENT = Path("/home/latty/Prog/__PERSO__/Volumetric_Dynamic_Lights/build/Volumetric_Dynamic_Lights")
CWD_CURRENT = Path("/home/latty/Prog/__PERSO__/Volumetric_Dynamic_Lights/build")

CONFIGS = [
    {
        "name": "Windowed (1280x720, Half-Res, No UI)",
        "args": ["--width", "1280", "--height", "720", "--res-div", "2", "--noise", "0", "--no-ui", "--no-hud", "--bench", "300"]
    },
    {
        "name": "Fullscreen (1920x1200, Half-Res, No Cache)",
        "args": ["--width", "1920", "--height", "1200", "--res-div", "2", "--shadow-cache", "0", "--no-ui", "--no-hud", "--bench", "300"]
    },
    {
        "name": "Fullscreen (1920x1200, Half-Res, Shadow Cache)",
        "args": ["--width", "1920", "--height", "1200", "--res-div", "2", "--shadow-cache", "1", "--no-ui", "--no-hud", "--bench", "300"]
    },
    {
        "name": "Fullscreen Ultra (1920x1200, Quarter-Res)",
        "args": ["--width", "1920", "--height", "1200", "--res-div", "4", "--shadow-cache", "1", "--no-ui", "--no-hud", "--bench", "300"]
    }
]

def run_bench(binary_path, cwd, args):
    res = subprocess.run([str(binary_path)] + args, cwd=str(cwd), env=ENV_PERF, capture_output=True, text=True)
    out = res.stdout + res.stderr
    
    # Try parsing [BENCHMARK_RESULT] format
    bench_match = re.search(r"avg_fps=([0-9.]+)\s+avg_ms=([0-9.]+)", out)
    if bench_match:
        return float(bench_match.group(2)), float(bench_match.group(1))

    ft_match = re.search(r"Average Frame Time:\s*([0-9.]+)\s*ms", out)
    fps_match = re.search(r"Average Framerate\s*:\s*([0-9.]+)\s*FPS", out)
    if ft_match and fps_match:
        return float(ft_match.group(1)), float(fps_match.group(1))
        
    print(f"Error running {binary_path}:\n{out}")
    return None, None

def main():
    print("=== Running A/B Performance Benchmark (300 frames per run, 3-run median) ===")
    results = []
    
    for cfg in CONFIGS:
        name = cfg["name"]
        args = cfg["args"]
        print(f"\nBenchmarking: {name} ...")
        
        base_runs_ft = []
        base_runs_fps = []
        curr_runs_ft = []
        curr_runs_fps = []
        
        # 3 runs
        for r in range(3):
            b_ft, b_fps = run_bench(BIN_BASELINE, CWD_BASELINE, args)
            c_ft, c_fps = run_bench(BIN_CURRENT, CWD_CURRENT, args)
            if b_ft:
                base_runs_ft.append(b_ft)
                base_runs_fps.append(b_fps)
            if c_ft:
                curr_runs_ft.append(c_ft)
                curr_runs_fps.append(c_fps)
        
        base_runs_ft.sort()
        base_runs_fps.sort()
        curr_runs_ft.sort()
        curr_runs_fps.sort()
        
        b_med_ft = base_runs_ft[1]
        b_med_fps = base_runs_fps[1]
        c_med_ft = curr_runs_ft[1]
        c_med_fps = curr_runs_fps[1]
        
        delta_ft = ((c_med_ft - b_med_ft) / b_med_ft) * 100.0
        delta_fps = ((c_med_fps - b_med_fps) / b_med_fps) * 100.0
        
        results.append({
            "name": name,
            "base_ft": b_med_ft,
            "base_fps": b_med_fps,
            "curr_ft": c_med_ft,
            "curr_fps": c_med_fps,
            "delta_ft": delta_ft,
            "delta_fps": delta_fps
        })
        print(f"  Baseline: {b_med_ft:.2f} ms ({b_med_fps:.1f} FPS)")
        print(f"  Current : {c_med_ft:.2f} ms ({c_med_fps:.1f} FPS) -> Delta FPS: {delta_fps:+.2f}%")

    print("\n\n=== FINAL COMPARISON SUMMARY ===")
    print("| Configuration | Baseline (Avant Rearch) | Current (Après Rearch & GL Modernize) | Delta Frametime | Delta FPS |")
    print("| :--- | :---: | :---: | :---: | :---: |")
    for r in results:
        print(f"| **{r['name']}** | {r['base_ft']:.2f} ms ({r['base_fps']:.1f} FPS) | {r['curr_ft']:.2f} ms ({r['curr_fps']:.1f} FPS) | **{r['delta_ft']:+.2f}%** | **{r['delta_fps']:+.2f}%** |")

if __name__ == "__main__":
    main()
