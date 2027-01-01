#!/bin/bash
# Keep the launchers and the CMake build on the same pinned toolchain.
set -euo pipefail
cd "$(dirname "$0")"
source tools/env.sh
if [[ "$(uname -s)" == Darwin ]]; then xcrun --find clang++ >/dev/null; fi
exec python3 tools/fetch-sdk.py --prefix "$scratch"
