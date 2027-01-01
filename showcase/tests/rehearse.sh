#!/bin/bash
# Repeatable pre-release checks. All Qt runs are offscreen.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
export QT_QPA_PLATFORM=offscreen
unset QT_SCALE_FACTOR QT_SCREEN_SCALE_FACTORS BQT_TRACE BQT_FULL_REDRAW BQT_FULL_LAYOUT BQT_RENDERER
./build.sh showcase --test
unset BQT_TOUR
if [[ "${1:-}" == --tour ]]; then ./tools/tour.sh; else ./tests/metal.sh; fi
./build.sh showcase
codesign --verify --deep build/Showcase.app
./Run.command --check
cmp build/showcase.png "$scratch/launch-showcase.png"
./Run.command --demo 07 --check
cmp build/screens/07.png "$scratch/launch-showcase07.png"
./Run.command --present 12 --check
test "$(sips -g pixelHeight "$scratch/launch-showcase12.png" | awk '/pixelHeight/{print $2}')" == 644
echo 'Passed all 20 demos, packaged launcher and direct entry checks.'
