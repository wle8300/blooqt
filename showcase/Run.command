#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
name=Showcase
target=showcase
demo=""
entry=--demo
case "${1:-}" in
    --demo|--present)
        entry="$1"
        if [[ $# -lt 2 || ! "$2" =~ ^(0?[1-9]|1[0-9]|20)$ ]]; then echo 'Choose a demo from 1 to 20.' >&2; exit 2; fi
        demo="$2"; shift 2 ;;
    showcase) shift ;;
    cabin) name=Cabin; target=cabin; shift ;;
    gallery) name=Gallery; target=gallery; shift ;;
    counter) name=Counter; target=counter; shift ;;
esac
case "${1:-}" in
    --test|--gpu-test|--dev) [[ -z "$demo" ]] || exit 2; exec ./build.sh "$target" "$1" ;;
    --check|"") ;;
    *) echo "Usage: ./Run.command [--demo NUMBER|--present NUMBER|showcase|cabin|gallery|counter] [--check|--test|--gpu-test|--dev]" >&2; exit 2 ;;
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
    set -- --snapshot "$scratch/launch-$target$demo.png"
    if [[ -n "$demo" ]]; then set -- "$@" "$entry" "$demo"; fi
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software "$app/Contents/MacOS/$name" "$@"
    echo "Rendered $scratch/launch-$target$demo.png"
    exit
fi
if [[ -n "$demo" ]]; then exec "$app/Contents/MacOS/$name" "$entry" "$demo"; fi
exec open "$app"
