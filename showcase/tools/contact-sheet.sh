#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
ffmpeg -nostdin -v error -y -start_number 1 -i build/metal/%02d.png -i build/metal/menu.png \
    -filter_complex "[0:v]scale=560:322:flags=lanczos,tile=5x4:padding=16:margin=32:color=0x303440,pad=iw:ih+138:0:138:color=0x101219,drawtext=fontfile=/System/Library/Fonts/SFNS.ttf:text='BloodQt Showcase':fontsize=64:x=182:y=43:fontcolor=0xf2f6fa,drawtext=fontfile=/System/Library/Fonts/SFNS.ttf:text='20 applications     /     Blood + Qt Quick':fontsize=36:x=w-text_w-49:y=53:fontcolor=0xc6cddb[apps];[1:v]crop=80:58:26:36,scale=144:104:flags=lanczos[mark];[apps][mark]overlay=x=22:y=17:format=rgb" \
    -frames:v 1 build/showcase-overview.png
