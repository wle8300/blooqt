#!/bin/bash
# Recreate the private build cache. Does not modify the system Qt or Blood install.
set -euo pipefail
cd "$(dirname "$0")"
source tools/env.sh
[[ "$(uname -sm)" == "Darwin arm64" ]] || { echo "This build kit targets Apple silicon." >&2; exit 1; }
xcrun --find clang++ >/dev/null
mkdir -p "$scratch/archives"
fetch() {
    local file="$1" url="$2" hash="$3"
    if [[ ! -f "$file" ]]; then
        curl --fail --silent --show-error --location --retry 2 --proto '=https' \
             --proto-redir '=https' "$url" -o "$file.part"
        printf '%s  %s\n' "$hash" "$file.part" | shasum -a 256 -c -
        mv "$file.part" "$file"
    else
        printf '%s  %s\n' "$hash" "$file" | shasum -a 256 -c -
    fi
}
archives="${BQT_ARCHIVES:-$scratch/archives}"
fetch "$archives/blood.tar.gz" \
    https://github.com/anomalyco/blood/releases/download/v0.0.28/blood-0.0.28-macos-arm64.tar.gz \
    67037f4b13d6e8eacfd9f320dac2a02f9f6fe393263bed06d02ba281db2d9ee1
repository=https://download.qt.io/online/qtsdkrepository/mac_x64/desktop/qt6_6102/qt6_6102/qt.qt6.6102.clang_64
suffix=MacOS-MacOS_15-Clang-MacOS-MacOS_15-X86_64-ARM64.7z
fetch "$archives/qtbase.7z" "$repository/6.10.2-0-202601261210qtbase-$suffix" \
    29f8ae84c74e5f3b48f136d22971eec321e79645a7087804b8fdf9976a99e01b
fetch "$archives/qtdeclarative.7z" "$repository/6.10.2-0-202601261210qtdeclarative-$suffix" \
    81bfcbe1d1244ff8c7347d5aa309a68fdbe8db71ba696721eebd4935970b9cc7

# Always unpack into this project's cache, even if a system QT_ROOT is currently set.
mkdir -p "$scratch/toolchain" "$scratch/sdk"
tar -xzf "$archives/blood.tar.gz" -C "$scratch/toolchain"
tar -xf "$archives/qtbase.7z" -C "$scratch/sdk" 'lib/Qt*.framework' 'plugins/platforms'
tar -xf "$archives/qtdeclarative.7z" -C "$scratch/sdk" 'lib/QtQuick.framework' \
    'lib/QtQml*.framework' 'include/QtQmlIntegration'
"$scratch/toolchain/blood" --version
echo "Ready in $scratch"
