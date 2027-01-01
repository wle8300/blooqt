#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
name=Cabin
target=cabin
case "${1:-}" in
    cabin) shift ;;
    gallery) name=Gallery; target=gallery; shift ;;
    counter) name=Counter; target=counter; shift ;;
    preferences) name=Preferences; target=preferences; shift ;;
esac
case "${1:-}" in
    --test|--gpu-test|--dev) exec ./build.sh "$target" "$1" ;;
    --check|"") ;;
    *) echo "Usage: ./Run.command [cabin|gallery|counter|preferences] [--check|--test|--gpu-test|--dev]" >&2; exit 2 ;;
esac
app="$PWD/build/$name.app"
if [[ ! -x "$app/Contents/MacOS/$name" ]]; then ./build.sh "$target"; fi
codesign --verify --deep "$app"
# iCloud Drive attaches FinderInfo to app bundles. Launch a verified local
# copy when metadata in a synced directory prevents strict verification.
if ! codesign --verify --deep --strict "$app" 2>/dev/null; then
    source tools/env.sh
    version=$(shasum -a 256 "$app/Contents/MacOS/$name" | cut -c1-24)
    path="$BQT_CACHE/launch-$version"
    mkdir -p "$path"
    if ! codesign --verify --deep --strict "$path/$name.app" 2>/dev/null; then
        ditto --norsrc "$app" "$path/$name.app"
        codesign --verify --deep --strict "$path/$name.app"
    fi
    cmp "$app/Contents/MacOS/$name" "$path/$name.app/Contents/MacOS/$name"
    app="$path/$name.app"
fi
if [[ "${1:-}" == --check ]]; then
    source tools/env.sh
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
        "$app/Contents/MacOS/$name" --snapshot "$scratch/launch-$target.png"
    echo "Rendered $scratch/launch-$target.png"
    exit
fi
exec open "$app"
