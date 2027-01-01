#!/bin/bash
# One benchmark session loads the independent Cabin builds.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
# Keep pinned builds separate from old caches where v8 was the working tree.
root="$scratch/pinned-7-8"
mkdir -p "$root"
flags=(-DQT_GUI_LIB -DQT_CORE_LIB -std=c++17 -O2 -fobjc-arc -mmacosx-version-min=15.0
       -Ibench/driver -I"$QT_ROOT/include" -F"$QT_ROOT/lib" -Wl,-rpath,"$QT_ROOT/lib"
       -framework QtQuick -framework QtGui -framework QtCore -framework QtQml -framework QtTest
       -framework Metal -framework Foundation -framework CoreFoundation)
compile_version() {
    local version=$1 src=$2 dir="$root/v$1" extra=""
    extra=',"ui_time","ui_animating","ui_work","ui_incremental","ui_scope","ui_layers"'
    extra+=',"ui_step_patch","ui_dial_patch","ui_patch_kind"'
    extra+=',"ui_paint_only","ui_toggle_patch"'
    local stage
    stage=$(mktemp -d "$root/source-$version.XXXXXXXX")
    mkdir -p "$dir" "$stage/app"
    cp -R "$src/framework" "$stage/"
    cp "$src/cabin/"*.blood "$stage/app/"
    local symbols
    if [[ "$version" == 9 ]]; then
        source tools/adapter.sh
        stage_adapter "$src" cabin "$stage/app"
    else
        sed '1s/namespace app/namespace cabin/' "$src/host/entry.blood" > "$stage/app/entry.blood"
        symbols='"ui_config","ui_title","ui_open","ui_close","ui_frame","ui_input"'$extra
    fi
    printf '%s\n' 'Workspace { members: ["framework", "app"] }' > "$stage/workspace.blood"
    cat > "$stage/app/package.blood" <<MANIFEST
Package {
    name: "cabin", caps: [], deps: [Dep { name: "bqt" }],
    ffi: Ffi { symbols: [$symbols] }
}
MANIFEST
    (cd "$stage"; BLOOD_DB="$stage-db" blood build cabin --release --emit staticlib --emit-header "$dir/app.h" -o "$dir/app.a")
    clang++ "${flags[@]}" -DPHASE="$version" -I"$src/host" -I"$dir" \
        -dynamiclib -fvisibility=hidden -fvisibility-inlines-hidden -Wl,-exported_symbol,_bqt_trial \
        bench/cabin.mm "$dir/app.a" -o "$dir/cabin.dylib"
    # Only the dynamic libraries are needed for measurement.
    if [[ "$stage" == "$root/source-$version."* ]]; then rm -rf "$stage" "$stage-db"; fi
}
compile_snapshot() {
    local archive="bench/phase$1-source.tar.gz" src
    printf '%s  %s\n' "$2" "$archive" | shasum -a 256 -c -
    src=$(mktemp -d "$root/phase$1.XXXXXXXX")
    tar -xzf "$archive" -C "$src"
    compile_version "$1" "$src"
}
phase7=a84b122abb4a1b27ea35f85012f34fe316591111f3d740f677d45b40f1c7fa5d
phase8=e29c6ed474a961cd36e56879f4063a6b4d730d7c3099817c1be25dbf56d2549c
mode=animated
case "${1:-all}" in
    --build|all)
        compile_snapshot 7 "$phase7"
        compile_snapshot 8 "$phase8"
        clang++ "${flags[@]}" bench/session.mm -o "$root/session"
        if [[ "${1:-}" == --build ]]; then exit 0; fi ;;
    --measure) ;;
    --check) mode=check ;;
    --verify-current|--verify-current-metal)
        mode=${1#--}
        root=$(mktemp -d "$scratch/current.XXXXXXXX")
        compile_snapshot 8 "$phase8"
        compile_version 9 "$project"
        clang++ "${flags[@]}" bench/session.mm -o "$root/session" ;;
    *) echo 'Usage: ./bench/run.sh [--build|--measure|--check|--verify-current|--verify-current-metal]' >&2; exit 2 ;;
esac
[[ -x "$root/session" ]] || { echo 'Run ./bench/run.sh --build first.' >&2; exit 2; }
samples=${BQT_GESTURES:-16}
runs=${BQT_RUNS:-24}
for count in "$samples" "$runs"; do
    [[ "$count" =~ ^[1-9][0-9]*$ ]] && (( count%2==0 && count<=1000 )) || { echo 'Use even counts from 2 to 1000.' >&2; exit 2; }
done
export QT_PLUGIN_PATH="$QT_ROOT/plugins" QT_QPA_PLATFORM=offscreen QSG_RENDER_LOOP=basic BQT_REDUCED_MOTION=0
unset BQT_FULL_REDRAW BQT_TRACE BQT_RENDERER BQT_FULL_LAYOUT BQT_NO_LAYERS BQT_PREVIEW_DIR
unset QMLSCENE_DEVICE QT_SCALE_FACTOR QT_SCREEN_SCALE_FACTORS QT_QUICK_BACKEND
result=$(mktemp -d "$root/results.XXXXXXXX")
printf '%s\n' 'phase,run,workload,gesture,tick,time_ms,input_us,sync_us,wall_us,tile_bytes,vertex_bytes,text_nodes,changed,total,gpu_us,visited,reused,rebuilt' > "$result/raw.csv"
{
    sw_vers
    blood --version
    if [[ "$mode" == animated ]]; then
        printf 'Release, %s, %s gestures per case per run, %s runs\n' "$mode" "$samples" "$runs"
        printf 'Single offscreen QQuickWindow, QQuickRenderControl, separate modules, one untimed audit before measurements.\n'
    else
        printf 'Release, %s, one untimed audit with a single offscreen QQuickRenderControl.\n' "$mode"
    fi
} > "$result/system.txt"
if [[ "$mode" == check || "$mode" == verify-current ]]; then
    unset QSG_RHI_BACKEND
    export QT_QUICK_BACKEND=software
else
    export QSG_RHI_BACKEND=metal
fi
"$root/session" "$root" "$result" "$mode" "$runs" "$samples"
if [[ "$mode" != animated ]]; then
    cat "$result/system.txt"
    exit 0
fi
./bench/report.sh "$result/raw.csv" > "$result/results.md"
mkdir -p build/benchmark
cp "$result/"{raw.csv,system.txt,results.md,cabin.png} build/benchmark/
cat build/benchmark/results.md
