#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
stage="$scratch/showcase/src/out"
if [[ ! -f "$stage/app.a" || ! -f "$stage/app.h" ]]; then
    echo 'Build the showcase with ./build.sh showcase --test first.' >&2
    exit 2
fi
clang++ -DBQT_SHOWCASE -DQT_GUI_LIB -DQT_CORE_LIB -std=c++17 -O2 -fobjc-arc -mmacosx-version-min=15.0 \
    -Ihost -Itests -I"$stage" -I"$QT_ROOT/include" -F"$QT_ROOT/lib" -Wl,-rpath,"$QT_ROOT/lib" \
    -framework QtQuick -framework QtGui -framework QtCore -framework QtQml -framework QtTest \
    -framework Metal -framework Foundation -framework CoreFoundation \
    tests/metal.mm "$stage/app.a" -o "$stage/rehearse"
export QT_PLUGIN_PATH="$QT_ROOT/plugins" QT_QPA_PLATFORM=offscreen QSG_RENDER_LOOP=basic BQT_REDUCED_MOTION=0
unset BQT_FULL_REDRAW BQT_TRACE BQT_RENDERER BQT_FULL_LAYOUT BQT_NO_LAYERS BQT_PREVIEW_DIR
unset QMLSCENE_DEVICE QT_SCALE_FACTOR QT_SCREEN_SCALE_FACTORS QT_QUICK_BACKEND
"$stage/rehearse"
