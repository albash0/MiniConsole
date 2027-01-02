#!/bin/sh
set -eu
sketch_dir=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
test_build=$(mktemp -d /tmp/miniconsole-tests.XXXXXX)
trap 'rm -rf "$test_build"' EXIT
cxx=${CXX:-clang++}
display_flags=""
if [ "${DISPLAY_PROFILE:-oled}" = tft ]; then display_flags="-DMINICONSOLE_TFT114=1"; fi
for test in snes_scale snake blocks arcade suspend party doom_input theme snake_motion sound motorways motorways_endless motorways_balance block_battle partners partners_network switchback switchback_network switchback_endless switchback_courses switchback_cars salvage salvage_link room_link pong esplights_protocol fuse_yard redline_relay; do
  "$cxx" -std=c++17 -O1 -g -fsanitize=address,undefined "$sketch_dir/tests/${test}_test.cpp" -o "$test_build/$test"
  "$test_build/$test"
done
"$cxx" -std=c++17 -O1 -g -fsanitize=address,undefined -DARDUINO=10819 \
  -I"$sketch_dir/tests/host" -I"$sketch_dir/../libraries/Adafruit_GFX_Library" \
  -I"$sketch_dir/../libraries/Adafruit_BusIO" \
  "$sketch_dir/tests/oled_transfer_test.cpp" "$sketch_dir/../libraries/Adafruit_GFX_Library/Adafruit_GFX.cpp" \
  -o "$test_build/oled_transfer"
"$test_build/oled_transfer"
for test in ui suspend_ui going_out party_ui sound_ui music_ui auto_sleep_ui motorways_ui motorways_tools motorways_diagonal block_battle_ui partners_ui salvage_ui pine_ui console_name_ui web_preset_ui wireless_ui light_ui decorative_ui; do
"$cxx" -std=c++17 -O1 -g -fsanitize=address,undefined -DARDUINO=10819 -DMINICONSOLE_HOST_TEST=1 $display_flags \
  -I"$sketch_dir/tests/host" -I"$sketch_dir/../libraries/Adafruit_GFX_Library" \
  -I"$sketch_dir/../libraries/DiablitoOLED/src" \
  -I"$sketch_dir/../libraries/Adafruit_BusIO" \
  "$sketch_dir/tests/${test}_test.cpp" "$sketch_dir/../libraries/Adafruit_GFX_Library/Adafruit_GFX.cpp" \
  -o "$test_build/$test"
"$test_build/$test" "$@"
done
for test in tft appearance_ui native_games themed_games game_theme_ui switchback_ui tft_features v5 rail_games_ui; do
"$cxx" -std=c++17 -O1 -g -fsanitize=address,undefined -DARDUINO=10819 -DMINICONSOLE_HOST_TEST=1 -DMINICONSOLE_TFT114=1 \
  -I"$sketch_dir/tests/host" -I"$sketch_dir/../libraries/Adafruit_GFX_Library" \
  -I"$sketch_dir/../libraries/DiablitoOLED/src" \
  -I"$sketch_dir/../libraries/Adafruit_BusIO" \
  "$sketch_dir/tests/${test}_test.cpp" "$sketch_dir/../libraries/Adafruit_GFX_Library/Adafruit_GFX.cpp" \
  -o "$test_build/$test"
"$test_build/$test" "$@"
done
