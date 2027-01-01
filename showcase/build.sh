#!/bin/bash
# Blood compiles the active app and framework. Release builds never load external code.
set -euo pipefail
cd "$(dirname "$0")"
source tools/env.sh
mkdir -p "$scratch/cache" build
if ! command -v blood >/dev/null; then echo 'Run ./bootstrap.sh to prepare the build cache.' >&2; exit 1; fi
target="${1:-showcase}"
mode="${2:-release}"
[[ "$target" =~ ^[a-z][a-z0-9_]*$ ]] || { echo 'Invalid app name.' >&2; exit 1; }
if [[ "$target" == cabin ]]; then source_dir=cabin; else source_dir="examples/$target"; fi
[[ -f "$source_dir/app.blood" ]] || { echo "Missing $source_dir/app.blood" >&2; exit 1; }
case "$mode" in
    release|--test|--gpu-test) dev=0 ;;
    --dev|--dev-test|--module) dev=1 ;;
    *) echo "Usage: ./build.sh APP [--test | --gpu-test | --dev]" >&2; exit 1 ;;
esac

if [[ "$mode" != --module ]]; then
    blood check
    blood lint
    blood test --engine native
fi

# Separate the release and development databases. Each editor session builds
# in its own cache so simultaneous watchers never race on compiler inputs.
dir="$scratch/$target"
if [[ "$dev" == 1 ]]; then
    if [[ "$mode" == --module ]]; then
        dir=${BQT_SESSION:?Run the development host to compile a reload}
        [[ "$dir" == "$scratch"/session.* && "${3%/*}" == "$dir" && "${3##*/}" == reload-*.dylib ]] || exit 2
    else
        dir=$(mktemp -d "$scratch/session.XXXXXXXX")
        export BQT_SESSION="$dir"
    fi
fi
root="$project"
if [[ "$mode" == --dev || "$mode" == --dev-test ]]; then
    # Use a source snapshot so edits made while Clang is running are noticed
    # by the first watcher scan, even when an editor saves by atomic rename.
    root="$dir/original"
    mkdir -p "$root/framework" "$root/$source_dir" "$root/host"
    cp framework/*.blood "$root/framework/"
    cp "$source_dir"/*.blood "$root/$source_dir/"
    cp host/{entry,state}.blood "$root/host/"
fi
stage="$dir/src"
mkdir -p "$stage"/{framework,app,out}
printf '%s\n' 'Workspace { members: ["framework", "app"] }' > "$stage/workspace.blood"
for part in framework app; do
    source="$root/framework"
    if [[ "$part" == app ]]; then source="$root/$source_dir"; fi
    for old in "$stage/$part"/*.blood; do
        if [[ -f "$old" && ! -f "$source/${old##*/}" ]]; then
            mv "$old" "$stage/out/obsolete-$part-${old##*/}"
        fi
    done
    cp "$source"/*.blood "$stage/$part/"
done
sed "1s/namespace app/namespace $target/" "$root/host/entry.blood" > "$stage/app/entry.blood"
extra=''
if [[ "$dev" == 1 ]]; then
    sed "1s/namespace app/namespace $target/" "$root/host/state.blood" > "$stage/app/dev_state.blood"
    extra=',"ui_snapshot","ui_restore","ui_abi"'
fi
if [[ "$target" == showcase && "$dev" == 0 ]]; then
    cp host/start_demo.blood "$stage/app/start_demo.blood"
    sed '1s/namespace app/namespace showcase/' host/state.blood > "$stage/app/persistence.blood"
    sed -i '' 's/s.tree, window(), width/s.tree, show_window(s.model), width/' "$stage/app/entry.blood"
    extra=',"ui_start_demo","ui_navigate","ui_snapshot","ui_restore","ui_abi"'
fi
cat > "$stage/app/package.blood" <<MANIFEST
Package {
    name: "$target", caps: [], deps: [Dep { name: "bqt" }],
    ffi: Ffi { symbols: ["ui_config","ui_title","ui_open","ui_close","ui_frame","ui_input","ui_time","ui_animating","ui_work","ui_incremental","ui_scope","ui_layers","ui_step_patch","ui_dial_patch","ui_patch_kind","ui_paint_only","ui_toggle_patch"$extra] }
}
MANIFEST
(
    cd "$stage"
    export BLOOD_DB="$dir/db"
    if [[ "$dev" == 1 ]]; then
        blood build "$target" --dev --emit cdylib --emit-header out/app.h -o "${3:-$dir/initial.dylib}"
    else
        blood check
        blood build "$target" --release --emit staticlib --emit-header out/app.h -o out/app.a
    fi
)
if [[ "$mode" == --module ]]; then
    if ! cmp -s "$dir/initial.h" "$stage/out/app.h"; then
        echo 'Native interface changed. Restart dev mode to rebuild the host.' >&2
        exit 2
    fi
    exit 0
elif [[ "$dev" == 1 ]]; then
    cp "$stage/out/app.h" "$dir/initial.h"
fi

if [[ ! -f "$QT_ROOT/lib/QtQuick.framework/QtQuick" ]]; then
    echo "Set QT_ROOT to a macOS Qt 6 SDK or run ./bootstrap.sh first." >&2
    exit 1
fi
flags=(-DQT_GUI_LIB -DQT_CORE_LIB -std=c++17 -O2 -mmacosx-version-min=15.0 -I"$stage/out" -I"$QT_ROOT/include" -F"$QT_ROOT/lib"
       -framework QtQuick -framework QtGui -framework QtCore -framework QtQml -framework CoreFoundation)
export QT_PLUGIN_PATH="$QT_ROOT/plugins"
if [[ "$target" == showcase && "$dev" == 0 ]]; then flags+=(-DBQT_SHOWCASE); fi
if [[ "$dev" == 1 ]]; then
    if [[ "$mode" == --dev-test ]]; then flags+=(-DBQT_DEV_TEST -framework QtTest); fi
    clang++ "${flags[@]}" -DBQT_DEV -Wl,-rpath,"$QT_ROOT/lib" host/main.cpp -o "$dir/studio"
    exec "$dir/studio" "$project" "$target" "$dir"
elif [[ "$target" == showcase && "$mode" == --gpu-test ]]; then
    exec ./tests/metal.sh
elif [[ "$mode" == --test || "$mode" == --gpu-test ]]; then
    clang++ "${flags[@]}" -DBQT_TEST -Itests -framework QtTest -Wl,-rpath,"$QT_ROOT/lib" \
        host/main.cpp "$stage/out/app.a" -o "$stage/out/test"
    if [[ "$mode" == --gpu-test ]]; then
        unset QT_QUICK_BACKEND
        QT_QPA_PLATFORM=cocoa QSG_RHI_BACKEND=metal BQT_REQUIRE_METAL=1 \
            "$stage/out/test" "$target" "$project/build/$target-metal.png"
    else
        QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
            "$stage/out/test" "$target" "$project/build/$target.png"
    fi
else
    clang++ "${flags[@]}" -Wl,-rpath,@executable_path/../Frameworks \
        host/main.cpp "$stage/out/app.a" -o "$stage/out/$target"
    name="$(printf '%s' "${target:0:1}" | tr '[:lower:]' '[:upper:]')${target:1}"
    ./tools/package.sh "$name" "$stage/out/$target" "$project/build"
fi
