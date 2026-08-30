BUILD_DIR ?= build

# High performance environment (No VSync, Multithreaded GL, Intel Iris GPU)
ENV_PERF = vblank_mode=0 __GL_SYNC_TO_VBLANK=0 mesa_glthread=true

.PHONY: all build run run-fs run-fast bench stress-fullscreen stress-fullscreen-fast test-fullscreen-golden clean podman-build podman-run docker-build docker-run conan fmt lint check stats

all: build

build:
	@mkdir -p $(BUILD_DIR)
	@cd $(BUILD_DIR) && cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ..
	@$(MAKE) -C $(BUILD_DIR)
	@cp -ru assets $(BUILD_DIR)/

# Run with all optimizations enabled by default (160+ FPS)
run: build
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights

# Run in Fullscreen mode (F11) with all optimizations
run-fs: build
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights --fullscreen

# Run in Ultra-Performance mode (Quarter resolution, max FPS)
run-fast: build
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights --res-div 4 --fullscreen

# One-shot benchmark comparing configurations
bench: build
	@echo "=== Benchmark 1: Baseline (No Cache, Half-Res) ==="
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights --width 1920 --height 1200 --res-div 2 --shadow-cache 0 --bench 100
	@echo "=== Benchmark 2: Optimized (Shadow Cache + Early-Out + Half-Res) ==="
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights --width 1920 --height 1200 --res-div 2 --shadow-cache 1 --bench 100
	@echo "=== Benchmark 3: Ultra Performance (Quarter-Res + All Optimizations) ==="
	@cd $(BUILD_DIR) && $(ENV_PERF) ./Volumetric_Dynamic_Lights --width 1920 --height 1200 --res-div 4 --shadow-cache 1 --bench 100

# Stress test rapid window <-> fullscreen toggling (suckless-ogl pattern)
stress-fullscreen: build
	@chmod +x scripts/test_stress_fullscreen.sh
	@./scripts/test_stress_fullscreen.sh $(BUILD_DIR)/Volumetric_Dynamic_Lights 50 40

stress-fullscreen-fast: build
	@chmod +x scripts/test_stress_fullscreen.sh
	@./scripts/test_stress_fullscreen.sh $(BUILD_DIR)/Volumetric_Dynamic_Lights 50 40 "--res-div 4"

# Golden reference frame verification across all targets (static & animated)
test-fullscreen-golden: build
	@python3 scripts/test_stress_fullscreen_golden.py

test-golden: test-fullscreen-golden

capture-golden: build
	@python3 scripts/capture_golden_references.py

# Code quality & static analysis (Go-Task integration)
fmt:
	@task fmt

lint:
	@task lint

check:
	@task check

stats:
	@task stats

podman-build:
	podman build -t volumetric-lights .

podman-run:
	podman run --rm -it --net=host -e DISPLAY=$(DISPLAY) -e vblank_mode=0 -e __GL_SYNC_TO_VBLANK=0 -e mesa_glthread=true -v /tmp/.X11-unix:/tmp/.X11-unix:ro --device /dev/dri volumetric-lights

docker-build:
	docker build -t volumetric-lights .

docker-run:
	docker run --rm -it --net=host -e DISPLAY=$(DISPLAY) -e vblank_mode=0 -e __GL_SYNC_TO_VBLANK=0 -e mesa_glthread=true -v /tmp/.X11-unix:/tmp/.X11-unix:ro --device /dev/dri volumetric-lights

conan:
	conan install . --output-folder=$(BUILD_DIR) --build=missing -s build_type=Release

clean:
	rm -rf $(BUILD_DIR) .lint_cache .cppcheck_cache
