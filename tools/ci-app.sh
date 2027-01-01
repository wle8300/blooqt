#!/usr/bin/env bash
# Share only the pinned SDK. Keep the build, generated Blood API, installed
# dependencies and snapshots separate for every app on the runner.
set -euo pipefail
app=${1:?app name}
build="$PWD/build/$app"
prefix="$RUNNER_TEMP/installed/$app"
cmake -G Ninja -S . -B "$build" -DCMAKE_BUILD_TYPE=Release \
    -DBLOOQT_APP="$app" -DBLOOQT_TEST_RHI=ON
cmake --build "$build" --parallel 2
ctest --test-dir "$build" -V -R '^software$' --no-tests=error
cmake --install "$build" --prefix "$prefix"

case "$RUNNER_OS" in
    Linux)
        tools/test-linux-displays.sh "$build" "$prefix" "$app"
        ;;
    macOS)
        bundle="$prefix/blooqt-$app.app"
        codesign --verify --deep --strict "$bundle"
        env -i PATH=/usr/bin:/bin HOME="$HOME" QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
            "$bundle/Contents/MacOS/blooqt-$app" --snapshot "$build/installed.png"
        test -s "$build/installed.png"
        ;;
    *) echo "Unsupported runner $RUNNER_OS" >&2; exit 1 ;;
esac
