#!/usr/bin/env bash
# Exercise the installed release on Ubuntu. Use Xvfb or headless Weston for
# the optional xcb and wayland checks. The default requires neither server.
set -euo pipefail
if [[ $# -lt 2 || $# -gt 4 || ! $2 =~ ^[a-z][a-z0-9_]*$ ]]; then
    echo "Usage: $0 PREFIX APP [offscreen|xcb|wayland] [OUTPUT.png]" >&2
    exit 2
fi
prefix=$(realpath -e "$1")
app=$2
platform=${3:-offscreen}
[[ -x "$prefix/bin/blooqt-$app" ]] || { echo "Missing installed blooqt-$app" >&2; exit 1; }

# A different prefix and an empty environment guard against relying on a
# build directory, a development PATH, LD_LIBRARY_PATH or QT_PLUGIN_PATH.
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
root="$tmp/relocated package"
mkdir -m 700 "$tmp/home" "$tmp/run"
cp -a "$prefix" "$root"
clean=(env -i PATH=/usr/bin:/bin LANG=C.UTF-8 HOME="$tmp/home")
case "$platform" in
    offscreen) clean+=(XDG_RUNTIME_DIR="$tmp/run") ;;
    xcb) clean+=(XDG_RUNTIME_DIR="$tmp/run" DISPLAY="${DISPLAY:?Start Xvfb first}"
                XAUTHORITY="${XAUTHORITY:-$HOME/.Xauthority}") ;;
    wayland) clean+=(XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:?Start Weston first}"
                     WAYLAND_DISPLAY="${WAYLAND_DISPLAY:?Set the Weston socket}") ;;
    *) echo "Unexpected QPA platform $platform" >&2; exit 2 ;;
esac

exe="$root/bin/blooqt-$app"
notices="$root/share/blooqt/notices"
for file in "$root/bin/qt.conf" "$root/plugins/platforms"/libq{offscreen,xcb,wayland}.so \
            "$root/plugins/wayland-shell-integration/libxdg-shell.so" \
            "$root/plugins/wayland-graphics-integration-client/libqt-plugin-wayland-egl.so" \
            "$root/plugins/xcbglintegrations/libqxcb-glx-integration.so" \
            "$notices"/{LICENSE,Blood-MIT.txt,Blood-third-party.md,Blood-Unicode.txt,Qt.txt,ICU-73.2.txt,LGPL-3.0-only.txt,GPL-3.0-only.txt}; do
    [[ -s "$file" ]] || { echo "Missing $file" >&2; exit 1; }
done

# Check plugin dependencies even when the current QPA cannot load that
# plugin. A distro Qt installation must not hide a missing packaged library.
for file in "$exe" "$root"/plugins/*/*.so; do
    deps=$("${clean[@]}" ldd "$file")
    if [[ $deps == *"not found"* || $deps != *"libQt6Core.so"* || $deps == *"libQt6Test.so"* ]]; then
        printf 'Unexpected dependencies in %s\n%s\n' "$file" "$deps" >&2
        exit 1
    fi
    while read -r line; do
        case "$line" in
            libQt6*|libicu*)
                path=${line#* => }
                path=${path% (*}
                [[ $(realpath -e "$path") == "$root"/lib/* ]] ||
                    { echo "External SDK dependency in $file: $line" >&2; exit 1; }
                ;;
        esac
    done <<< "$deps"
done

(
    cd "$tmp/home"
    "${clean[@]}" QT_QPA_PLATFORM="$platform" QT_QUICK_BACKEND=software \
        timeout 30 "$exe" --snapshot "$tmp/frame.png"
)
[[ -s "$tmp/frame.png" ]] || { echo "No frame captured" >&2; exit 1; }
if [[ $# == 4 ]]; then cp "$tmp/frame.png" "$4"; fi
echo "Verified relocated blooqt-$app with $platform and Qt Quick software rendering"
