#!/usr/bin/env bash
# =============================================================================
# STRESS TEST: Window <-> Fullscreen Toggle (inspired by suckless-ogl)
# =============================================================================

set -eo pipefail

APP_PATH="${1:-./build/Volumetric_Dynamic_Lights}"
ITERATIONS="${2:-50}"
DELAY_MS="${3:-50}"
APP_ARGS="${4:-}"
WINDOW_NAME="Volumetric Dynamic Lights"
LOG_FILE="stress_fullscreen.log"
TIMEOUT_SEC=5

if [ ! -f "$APP_PATH" ]; then
    echo "Error: Application binary not found at $APP_PATH. Build first."
    exit 1
fi

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m'

echo -e "${CYAN}╔══════════════════════════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║           FULLSCREEN TOGGLE STRESS TEST                     ║${NC}"
echo -e "${CYAN}╠══════════════════════════════════════════════════════════════╣${NC}"
echo -e "${CYAN}║${NC} Binary:     ${YELLOW}$APP_PATH $APP_ARGS${NC}"
echo -e "${CYAN}║${NC} Iterations: ${YELLOW}$ITERATIONS${NC}"
echo -e "${CYAN}║${NC} Delay:      ${YELLOW}${DELAY_MS}ms${NC}"
echo -e "${CYAN}║${NC} Timeout:    ${YELLOW}${TIMEOUT_SEC}s per toggle${NC}"
echo -e "${CYAN}╚══════════════════════════════════════════════════════════════╝${NC}"

rm -f "$LOG_FILE"
: >"$LOG_FILE"

echo -e "\n${CYAN}[INIT]${NC} Starting application..."
stdbuf -oL -eL "$APP_PATH" $APP_ARGS > >(tee "$LOG_FILE") 2>&1 &
APP_PID=$!

sleep 1.0

# Wait for window
WID=""
for _ in $(seq 1 30); do
    WID=$(xdotool search --name "$WINDOW_NAME" 2>/dev/null | head -n 1 || true)
    if [ -n "$WID" ]; then
        break
    fi
    sleep 0.2
done

if [ -z "$WID" ]; then
    echo -e "${RED}[FATAL]${NC} Window '$WINDOW_NAME' not found. Aborting."
    kill "$APP_PID" 2>/dev/null || true
    exit 1
fi

xdotool windowfocus "$WID" 2>/dev/null || true
xdotool windowactivate "$WID" 2>/dev/null || true
sleep 1.0

echo -e "\n${CYAN}[START]${NC} Beginning stress test: $ITERATIONS fullscreen toggle cycles"

SUCCESS_COUNT=0
HANG_COUNT=0
CRASH_DETECTED=false
START_TIME=$(date +%s)
EXPECT_FULLSCREEN=true

wait_for_log_pattern() {
    local pattern="$1"
    local line_before="$2"
    local timeout_ms=$((TIMEOUT_SEC * 1000))
    local poll_ms=50
    local waited=0

    while [ $waited -lt $timeout_ms ]; do
        if ! kill -0 "$APP_PID" 2>/dev/null; then
            return 1 # Crash
        fi

        local current_count
        current_count=$(grep -c "$pattern" "$LOG_FILE" 2>/dev/null || true)
        current_count=${current_count:-0}
        if [ "$current_count" -gt "$line_before" ]; then
            return 0
        fi

        sleep "0.$(printf '%03d' $poll_ms)"
        waited=$((waited + poll_ms))
    done
    return 2 # Timeout / Deadlock
}

send_toggle_key() {
    local target_wid
    target_wid=$(timeout 2 xdotool search --name "$WINDOW_NAME" 2>/dev/null | head -n 1 || true)
    if [ -n "$target_wid" ]; then
        timeout 2 xdotool windowfocus "$target_wid" 2>/dev/null || true
        timeout 2 xdotool windowactivate "$target_wid" 2>/dev/null || true
        sleep 0.02
    fi
    timeout 2 xdotool key --delay 0 f 2>/dev/null || true
}

for ((i = 1; i <= ITERATIONS; i++)); do
    if ! kill -0 "$APP_PID" 2>/dev/null; then
        echo -e "${RED}[CRASH]${NC} Application died at iteration $i / $ITERATIONS"
        CRASH_DETECTED=true
        break
    fi

    if $EXPECT_FULLSCREEN; then
        direction="-> FULLSCREEN"
        log_pattern="Switched to fullscreen"
    else
        direction="-> WINDOWED"
        log_pattern="Switched to windowed"
    fi

    count_before=$(grep -c "$log_pattern" "$LOG_FILE" 2>/dev/null || true)
    count_before=${count_before:-0}

    send_toggle_key

    if [ "$DELAY_MS" -gt 0 ]; then
        sleep "$(awk "BEGIN{printf \"%.3f\", $DELAY_MS/1000}")"
    fi

    wait_for_log_pattern "$log_pattern" "$count_before"
    status=$?

    if [ $status -eq 1 ]; then
        echo -e "${RED}[CRASH]${NC} Application crashed during Toggle #$i ($direction)"
        CRASH_DETECTED=true
        break
    elif [ $status -eq 2 ]; then
        HANG_COUNT=$((HANG_COUNT + 1))
        echo -e "${RED}[DEADLOCK]${NC} Toggle #$i timed out waiting for '$log_pattern'"
        kill -9 "$APP_PID" 2>/dev/null || true
        break
    fi

    if $EXPECT_FULLSCREEN; then
        EXPECT_FULLSCREEN=false
    else
        EXPECT_FULLSCREEN=true
    fi

    SUCCESS_COUNT=$((SUCCESS_COUNT + 1))

    if (((i * 2) % 20 == 0)) || ((i == ITERATIONS)); then
        elapsed=$(($(date +%s) - START_TIME))
        echo -e "${GREEN}[OK]${NC}    Toggle $i / $ITERATIONS completed (${elapsed}s elapsed, ${SUCCESS_COUNT} successful)"
    fi
done

END_TIME=$(date +%s)
TOTAL_TIME=$((END_TIME - START_TIME))

echo ""
echo -e "${CYAN}╔══════════════════════════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║                    STRESS TEST RESULTS                      ║${NC}"
echo -e "${CYAN}╠══════════════════════════════════════════════════════════════╣${NC}"
echo -e "${CYAN}║${NC} Toggles completed: ${GREEN}$SUCCESS_COUNT${NC} / $((ITERATIONS))"
echo -e "${CYAN}║${NC} Hangs detected:    $(if [ $HANG_COUNT -gt 0 ]; then echo -e "${RED}$HANG_COUNT${NC}"; else echo -e "${GREEN}0${NC}"; fi)"
echo -e "${CYAN}║${NC} Crash detected:    $(if $CRASH_DETECTED; then echo -e "${RED}YES${NC}"; else echo -e "${GREEN}NO${NC}"; fi)"
echo -e "${CYAN}║${NC} Total time:        ${TOTAL_TIME}s"
echo -e "${CYAN}╚══════════════════════════════════════════════════════════════╝${NC}"

if kill -0 "$APP_PID" 2>/dev/null; then
    echo -e "\n${CYAN}[CLEANUP]${NC} Sending ESC to terminate application..."
    target_wid=$(timeout 2 xdotool search --name "$WINDOW_NAME" 2>/dev/null | head -n 1 || true)
    if [ -n "$target_wid" ]; then
        timeout 2 xdotool windowfocus "$target_wid" 2>/dev/null || true
        timeout 2 xdotool key Escape 2>/dev/null || true
    fi
    sleep 0.5
    kill "$APP_PID" 2>/dev/null || true
fi

wait "$APP_PID" 2>/dev/null || true

if $CRASH_DETECTED || [ $HANG_COUNT -gt 0 ]; then
    echo -e "${RED}STRESS TEST FAILED!${NC}"
    exit 1
else
    echo -e "${GREEN}STRESS TEST PASSED ($SUCCESS_COUNT cycles with 0 errors)!${NC}"
    exit 0
fi
