#!/usr/bin/env bash
# Test both native QPA plugins on private displays. Mesa runs on the CPU in CI.
set -euo pipefail
build=${1:?build directory}
prefix=${2:?install prefix}
app=${3:?app name}
export XDG_RUNTIME_DIR
XDG_RUNTIME_DIR=$(mktemp -d)
cleanup() {
    if [[ -n ${weston_pid:-} ]]; then
        kill "$weston_pid" 2>/dev/null || true
        wait "$weston_pid" || true
    fi
    rm -rf -- "$XDG_RUNTIME_DIR"
}
trap cleanup EXIT
export LIBGL_ALWAYS_SOFTWARE=1
unset WAYLAND_DISPLAY DISPLAY
export QT_QPA_PLATFORM=xcb
xvfb-run -a ctest --test-dir "$build" -V -R '^rhi$' --no-tests=error
# A successful GL readback from llvmpipe is not proof of GPU acceleration.
if BQT_REQUIRE_HARDWARE=1 xvfb-run -a ctest --test-dir "$build" -V -R '^rhi$' \
    --no-tests=error > "$build/software-rejection.log" 2>&1; then
    echo "Software Mesa passed a physical GPU check" >&2
    exit 1
fi
grep -F 'physical GPU required' "$build/software-rejection.log"
xvfb-run -a tools/test-linux-package.sh "$prefix" "$app" xcb

export QT_QPA_PLATFORM=wayland WAYLAND_DISPLAY=blooqt-test
weston --backend=headless-backend.so --socket="$WAYLAND_DISPLAY" --idle-time=0 \
    --no-config --log="$build/weston.log" &
weston_pid=$!
for ((i=0; i<100; ++i)); do
    if [[ -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY" ]]; then break; fi
    if ! kill -0 "$weston_pid" 2>/dev/null; then break; fi
    sleep 0.1
done
if [[ ! -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY" ]]; then
    cat "$build/weston.log" >&2
    exit 1
fi
ctest --test-dir "$build" -V -R '^rhi$' --no-tests=error
tools/test-linux-package.sh "$prefix" "$app" wayland
