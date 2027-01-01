#!/bin/bash
# Test the live host against disposable copies of each app and the framework.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
fixture=$(mktemp -d "${TMPDIR:-/tmp}/bloodqt-reload.XXXXXXXX")
fixture=$(cd "$fixture" && pwd -P)
log="$fixture/session.log"
pid=

cleanup() {
    local rc=$?
    trap - EXIT
    if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
        touch "$BQT_CACHE/stop"
        for _ in {1..40}; do
            kill -0 "$pid" 2>/dev/null || break
            sleep 0.1
        done
        kill "$pid" 2>/dev/null || true
    fi
    if [[ $rc -ne 0 && -f "$log" ]]; then
        tail -n 100 "$log" >&2
    fi
    cd /
    rm -rf "$fixture"
    exit "$rc"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

# Reuse the SDK and compiler from tools/env.sh, but never the live compiler database.
export BQT_CACHE="$fixture/cache" QT_QUICK_BACKEND=software QT_QPA_PLATFORM=offscreen
mkdir -p "$fixture/project" "$BQT_CACHE"
cp -R build.sh tools host framework tests cabin examples workspace.blood "$fixture/project/"
cd "$fixture/project"
source_file=examples/counter/app.blood
cp "$source_file" "$fixture/original"
./build.sh counter --dev-test >"$log" 2>&1 &
pid=$!

fail() { echo "Hot reload test failed: $*" >&2; exit 1; }
occurrences() { awk -v marker="$1" 'index($0, marker) { n++ } END { print n+0 }' "$log"; }
await_marker() {
    local marker=$1 wanted=$2 deadline=$((SECONDS + ${3:-45}))
    while [[ $(occurrences "$marker") -lt $wanted ]]; do
        kill -0 "$pid" 2>/dev/null || fail "host exited while waiting for $marker"
        (( SECONDS < deadline )) || fail "timeout waiting for $marker ($wanted)"
        sleep 0.1
    done
}
stop_host() {
    touch "$BQT_CACHE/stop"
    deadline=$((SECONDS + 15))
    while kill -0 "$pid" 2>/dev/null; do
        (( SECONDS < deadline )) || fail 'host did not stop'
        sleep 0.1
    done
    wait "$pid" || fail 'host returned an error'
    pid=
}
check_totals() {
    [[ $(occurrences 'BQT_RELOAD installed') -eq $1 ]] || fail "expected $1 successful swaps"
    [[ $(occurrences 'BQT_RELOAD failed') -eq $2 ]] || fail "expected $2 rejected swaps"
}
# Atomic replacement tests the common editor save-by-rename pattern.
edit() {
    sed "$1" "$fixture/original" > "$fixture/change"
    mv "$fixture/change" "$source_file"
}
install_label() {
    edit "s/COUNT/COUNT $1/g"
    await_marker 'BQT_RELOAD installed' "$2"
    await_marker "BQT_TEST labels COUNT $1|1|Reset|Add one" 1
    check_totals "$2" "$3"
}

await_marker 'BQT_RELOAD ready' 1 120
await_marker 'BQT_TEST labels COUNT|1|Reset|Add one' 1
check_totals 0 0
install_label A 1 0
edit 's/priv fn view(/priv fn view(???/'
await_marker 'BQT_RELOAD failed' 1
check_totals 1 1
install_label B 2 1
edit 's/count:/total:/g; s/\.count/.total/g'
await_marker 'BQT_RELOAD failed' 2
check_totals 2 2
install_label C 3 2
# The framework's exported draw record must match the running C++ host.
cp framework/graphics.blood "$fixture/graphics"
awk '{print} /length: i32 = 0/ {print "    reserved: i32 = 0"}' "$fixture/graphics" > "$fixture/change"
mv "$fixture/change" framework/graphics.blood
await_marker 'BQT_RELOAD failed' 3
await_marker 'Native interface changed' 1
check_totals 3 3
mv "$fixture/graphics" framework/graphics.blood
await_marker 'BQT_RELOAD installed' 4
await_marker 'BQT_TEST labels COUNT C|1|Reset|Add one' 2

# A stale module can have the same C header but different input semantics.
cp host/state.blood "$fixture/state"
sed 's/ui_abi() -> i32 { 9 }/ui_abi() -> i32 { 8 }/' "$fixture/state" > "$fixture/change"
mv "$fixture/change" host/state.blood
await_marker 'Expected UI ABI 9, got 8' 1
await_marker 'BQT_RELOAD failed' 4
mv "$fixture/state" host/state.blood
await_marker 'BQT_RELOAD installed' 5
await_marker "BQT_TEST labels COUNT C|1|Reset|Add one" 3

# Both buttons use the same explicit ID. The warning must be visible even
# when tracing is disabled, and a corrected view must restore cleanly.
edit '/bqt.button<Action>/s/\(bqt.button<Action>.*)\),$/bqt.control<Action>(\1, 42, "Command", true),/'
await_marker 'Duplicate control ID 42' 1
await_marker 'BQT_RELOAD installed' 6
install_label D 7 4
stop_host
check_totals 7 4
echo 'Hot reload preserved state through syntax, schema, header and ABI errors and flagged duplicate IDs.'

# Restore non-default state after editing a view.
check_app() {
    local target=$1 point=$2 source=$3 old=$4 changed=$5 expected=$6
    log="$fixture/$target.log"
    export BQT_CACHE="$fixture/cache-$target"
    mkdir -p "$BQT_CACHE"
    BQT_TEST_POINT="$point" ./build.sh "$target" --dev-test >"$log" 2>&1 &
    pid=$!
    await_marker 'BQT_RELOAD ready' 1 120
    await_marker 'BQT_TEST labels' 1
    sed "s/$old/$changed/g" "$source" > "$fixture/change"
    mv "$fixture/change" "$source"
    await_marker 'BQT_RELOAD installed' 1
    await_marker "$expected" 1
    check_totals 1 0
    stop_host
    echo "$target hot reload preserved the edited controls."
}
check_app cabin 681,564 cabin/app.blood "Fan speed" "Blower" 'Blower|4'
check_app gallery 955,218 examples/gallery/app.blood "Signal preview" "Scope" 'Scope|Square'
check_app preferences 883,573 examples/preferences/app.blood "Output volume" "Output level" 'Output level|75%'
