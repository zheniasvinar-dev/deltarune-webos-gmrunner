#!/bin/sh
DIR="$(cd "$(dirname "$0")" && pwd)/game"
cd "$DIR" || exit 1
mkdir -p "$DIR/saves"
export LD_LIBRARY_PATH="$LD_LIBRARY_PATH:$DIR"
export LD_PRELOAD="$DIR/libwebos_shim.so"
export HOME="$DIR"
export XDG_DATA_HOME="$DIR/saves"
export SDL_VIDEODRIVER=wayland
export SDL_AUDIODRIVER=pulseaudio
export PULSE_SERVER=unix:/var/run/pulse/native
export PULSE_SINK=pcm_output
export WEBOS_GL_DISABLE_THREADED_RENDERING=1
# Tune based on TV RAM (48-80 for 860 MB TVs with large chapters, higher for Ch1)
export GMR_TEXTURE_BUDGET_MB=80
exec ./gmrunner ./data.win --save-dir "$DIR/saves" --stats > /tmp/gm_app.log 2>&1
