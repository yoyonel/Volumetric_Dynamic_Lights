# Volumetric Dynamic Lights

[![C++14](https://img.shields.io/badge/C%2B%2B-14-blue.svg)](https://en.cppreference.com/w/cpp/14)
[![OpenGL](https://img.shields.io/badge/OpenGL-3.3%2B-green.svg)](https://www.khronos.org/opengl/)
[![Dear ImGui](https://img.shields.io/badge/ImGui-1.91.8-orange.svg)](https://github.com/ocornut/imgui)
[![Zed IDE](https://img.shields.io/badge/Editor-Zed%20%7C%20Clangd-blueviolet.svg)](https://zed.dev)
[![License](https://img.shields.io/badge/License-MIT-lightgrey.svg)](LICENSE)

Real-time **Volumetric Light Scattering and Dynamic Shadowing** engine featuring **Temporal Anti-Aliasing (TAA) Reprojection Upsampling**, **Joint Bilateral Edge-Preserving Blur**, and **Henyey-Greenstein (Mie/Rayleigh) Phase Scattering**.

Based on the research and demo by **Sébastien Hillaire** (*"Volumetric Light Scattering and Shadowing with Temporal Up-sampling"*), modernized into a clean, modular, suckless C++14 architecture.

---

## 📸 Overview & Visual Showcase

```
                                      Light Source (Point Light)
                                             *  *  *
                                        *               *
             Camera                *                         *
              [o] ------------> |  PARTICIPATING MEDIUM (FOG)  |
               \                |                              |
                \-------------> |    Henyey-Greenstein P(θ,g)  |
                                |    Raymarching + Shadows     |
                                 *                           *
                                      *                 *
                                             *  *  *
```

### Visual Highlights & Screenshots

| 🌟 Volumetric Scattering & Dynamic Shadows | 🎛️ Interactive Controls & Telemetry HUD |
| :---: | :---: |
| ![Volumetric Scattering](docs/images/01_volumetric_scattering_hero.png) | ![ImGui & HUD Overlay](docs/images/02_imgui_controls_telemetry.png) |

| 💡 Moving Light Dynamic Crepuscular Rays | ⚡ Fast Quarter-Res TAA Mode (`--res-div 4`) |
| :---: | :---: |
| ![Animated Light](docs/images/03_animated_moving_light.png) | ![Fast Quarter Res TAA](docs/images/04_fast_quarter_res_taa.png) |

| 🎯 Visual Golden Reference Regression Suite (`task test:golden`) |
| :---: |
| ![Visual Golden Regression](docs/images/05_visual_regression_golden_validation.png) |

### Key Technical Capabilities

- **Raymarched In-Scattering**: Screen-space raymarching through dynamic participating media with configurable sample counts (4 to 64 steps) and noise jittering.
- **Henyey-Greenstein Phase Function**: Tunable anisotropy parameter $g \in [-0.90, +0.90]$ modeling isotropic (Rayleigh), forward (Mie/fog/dust/headlights), and backward scattering.
- **Virtual Omnidirectional Shadow Maps**: Real-time virtual depth cubemap with shadow-caching and time-sliced face invalidation (1, 2, 3, or 6 faces/frame).
- **Temporal Reprojection & History Blending**: Camera reprojection and velocity rejection matrix to accumulate half/quarter-resolution volumetric samples over time without ghosting.
- **Guided Joint Bilateral Filtering**: Separable 5-tap and 9-tap depth-aware bilateral blur preventing light bleeding across geometry silhouettes.
- **Multi-Light Support**: Dynamic multi-point-light architecture (Key light, Fill light, Rim light, Accent light) with independent phase, color, radius, and orbit controls.
- **Suckless Dear ImGui Interface**: Live profiling metrics, GPU frame times, scene tessellation controls, and cinematic physical phase presets.

---

## 🏛️ Rendering Pipeline Architecture

```mermaid
flowchart TD
    subgraph S1["1. Main Scene Pass"]
        A["Scene Geometry"] --> B["Forward Color & Hi-Res Depth FBO"]
    end

    subgraph S2["2. Shadow Pass"]
        C["Point Lights"] --> D["Virtual Depth Cubemap (6 Faces)"]
    end

    subgraph S3["3. Depth Downsample"]
        B --> E["Rank/Median Downsample (Half / Quarter Depth)"]
    end

    subgraph S4["4. Volumetric Raymarching"]
        D --> F["In-Scattering Raymarching Pass"]
        E --> F
        G["Henyey-Greenstein Phase"] --> F
        H["Temporal Noise Jitter"] --> F
        F --> I["Low-Res Volumetric Buffer"]
    end

    subgraph S5["5. Temporal & Spatial Filtering"]
        I --> J["TAA Reprojection & History Accumulation"]
        J --> K["Separable 9-Tap Joint Bilateral Blur"]
    end

    subgraph S6["6. Composite & Tone Mapping"]
        B --> L["Guided Joint Bilateral Upsampling"]
        K --> L
        L --> M["ACES/sRGB Tone Mapping -> Backbuffer"]
    end
```

---

## 🔬 Physical Scattering Theory: Henyey-Greenstein Phase

The angular distribution of scattered photons is governed by the **Henyey-Greenstein Phase Function** $P(\theta, g)$:

$$P(\theta, g) = \frac{1 - g^2}{4\pi (1 + g^2 - 2g\cos\theta)^{3/2}}$$

- $\theta$: Scattering angle between incident light vector $\vec{L}$ and camera view ray $\vec{V}$ ($\cos\theta = \vec{L}_{\text{norm}} \cdot \vec{V}_{\text{norm}}$).
- $g \in [-0.90, +0.90]$: Medium anisotropy factor.

| Preset | Anisotropy ($g$) | Physical Medium / Visual Effect |
| :--- | :---: | :--- |
| **Isotropic (Rayleigh)** | `0.00` | Uniform spherical halo (clean air, fine gas molecules) |
| **Dust / Sand** | `+0.35` | Subtle forward dispersion, dusty rooms |
| **Morning Fog** | `+0.55` | Dense fog, pronounced volumetric glow |
| **God Rays** | `+0.70` | Intense cinematic crepuscular beams through obstacles |
| **Flashlight / Torch** | `+0.80` | High-contrast forward beam (*Alan Wake* style) |
| **Car Headlights** | `+0.88` | Ultra-focused piercing directional beam |
| **Backscatter** | `-0.35` | Retro-reflective mist / retro-scattering |

---

## 🗂️ Project Directory Structure

```
Volumetric_Dynamic_Lights/
├── assets/
│   ├── shaders/                 # GLSL shader sources (Surface, Volumetric, Blur, TAA, Composite)
│   └── textures/                # Texture assets
├── deps/
│   └── imgui/                   # Dear ImGui (v1.91.8) + FreeGLUT/OpenGL2 backends
├── docs/                        # Architectural documentation & technical notes
├── scripts/
│   ├── capture_golden_references.py   # Golden reference test generation
│   ├── test_golden_fullscreen.py      # Automated headless visual verification test
│   └── lint.sh                        # Incremental parallel clang-tidy runner
├── src/
│   ├── core/                    # App lifecycle, FreeGLUT bootstrap, Config parsing, GpuTimers
│   ├── math/                    # Modern C++14 MathLib (Matrix4, Vector3/4, Quaternion, Frustum)
│   ├── pipeline/                # PipelineRenderer, AppUI (Dear ImGui controls & HUD)
│   ├── render/                  # FrameBufferObject, CubeBufferObject, GPUProgram, OGLShapes
│   └── scene/                   # Camera3D (6-DOF FPS), PointLightState, SceneGeometry
├── tests/
│   └── golden/                  # Deterministic reference frames for regression tests
├── .clangd                      # Clangd LSP configuration
├── .clang-format                # Code style definition
├── .zed/                        # Zed IDE settings and integrated task configurations
├── CMakeLists.txt               # CMake 3.16+ build script
├── Makefile                     # Root build and run helper
└── Taskfile.yml                 # Task runner for formatting, linting, and checks
```

---

## 🚀 Quickstart & Build Instructions

### Prerequisites (Debian/Ubuntu/Mint)

```bash
sudo apt update
sudo apt install -y build-essential cmake libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev libglew-dev libx11-dev libxrandr-dev libxi-dev
```

### 1. Build & Run Locally

```bash
# Clone repository
git clone https://github.com/yoyonel/Volumetric_Dynamic_Lights.git
cd Volumetric_Dynamic_Lights

# Build executable
make build

# Launch application
make run

# Run quick 60-frame benchmark
make bench
```

### 2. Build & Run via Container (Podman / Docker)

```bash
# Build container image
make podman-build

# Run with GPU and X11 display passthrough
make podman-run
```

---

## 🎮 Controls & Keybindings

| Key / Input | Action |
| :--- | :--- |
| **`[F11]`** / **`[F]`** | Toggle Fullscreen $\longleftrightarrow$ Windowed mode |
| **`[C]`** | Toggle 360° FPS Mouse Capture (Free-look mode) |
| **`[W]` / `[A]` / `[S]` / `[D]`** | Move Camera Forward / Left / Backward / Right |
| **`[Space]` / `[Left Shift]`** | Move Camera Up / Down |
| **`[F1]` / `[H]`** | Toggle Dear ImGui Control Window |
| **`[F2]`** | Toggle Compact HUD Performance Overlay |
| **`[T]`** | Cycle Temporal Upsampling Mode (Off $\to$ Blend $\to$ TAA Reprojection) |
| **`[B]`** | Cycle Bilateral Blur (Off $\to$ 5-tap $\to$ 9-tap Edge-Aware) |
| **`[N]`** | Toggle Temporal Jitter Noise |
| **`[L]`** | Toggle Key Light Orbit Animation |
| **`[Esc]`** | Exit Application |

---

## ⚙️ Command-Line Options (CLI)

The application provides deterministic command-line parameters for benchmarking, testing, and custom resolutions:

```bash
./build/Volumetric_Dynamic_Lights [OPTIONS]
```

| Option | Argument | Description | Default |
| :--- | :--- | :--- | :--- |
| `--fullscreen`, `-f` | — | Start directly in borderless fullscreen mode | `Windowed` |
| `--width` | `<int>` | Set initial window / viewport width | `1280` |
| `--height` | `<int>` | Set initial window / viewport height | `720` |
| `--res-div` | `1 \| 2 \| 4` | Volumetric buffer resolution divider (1=Full, 2=Half, 4=Quarter) | `2` |
| `--bench`, `--frames`| `<int>` | Run headless/fixed frame count, report avg FPS/ms, and exit | `0` (interactive) |
| `--dump-frame` | `<path>` | Save target test frame as PNG screenshot | `""` |
| `--moving-light` | `0 \| 1` | Enable key light orbital motion | `0` |
| `--taa` | `0 \| 1 \| 2` | TAA upsampling mode (0=Off, 1=Blend, 2=Reprojection) | `2` |
| `--blur` | `0 \| 1 \| 2` | Bilateral blur filter (0=Off, 1=5-tap, 2=9-tap) | `2` |
| `--noise` | `0 \| 1` | Raymarching temporal jitter noise | `1` |
| `--ui` | `0 \| 1` | Show/Hide Dear ImGui control window | `1` |
| `--hud` | `0 \| 1` | Show/Hide compact telemetry HUD | `1` |

---

## 🛠️ Zed IDE & Clangd Integration

The project provides zero-configuration support for **[Zed IDE](https://zed.dev)** and **`clangd`**:

1. **Compilation Database**: Automatic `compile_commands.json` symlinked in the root directory.
2. **LSP Configuration**: [`.clangd`](file:///.clangd) configured with `-D__linux__=1`, header inclusion paths (`src/`, `deps/imgui`), and strict clang-tidy diagnostics.
3. **Format on Save**: [`.zed/settings.json`](file:///.zed/settings.json) configures automatic `clang-format` on save for C/C++ files.
4. **Integrated Zed Tasks**: [`.zed/tasks.json`](file:///.zed/tasks.json) integrates build, run, benchmark, formatting, and lint tasks directly in Zed's command palette.

### Quality & Linter Commands

```bash
# Format domain sources in-place
task fmt

# Fast incremental lint (clang-format check + cppcheck + clang-tidy)
task check

# Clear linting caches
task lint:clean
```

---

## 📜 Credits & References

- **Sébastien Hillaire**: Original algorithm, whitepaper, and demo (*"Volumetric Light Scattering and Shadowing with Temporal Up-sampling"*, 2004–2015).
- **Fabien Sanglard**: Real-time volumetric light scattering and epipolar geometry references.
- **Omar Cornut**: [Dear ImGui](https://github.com/ocornut/imgui) immediate mode GUI library.
- **Sean Barrett**: [stb_image_write.h](https://github.com/nothings/stb) single-header PNG export library.
