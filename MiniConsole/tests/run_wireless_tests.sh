#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
CXX=${CXX:-clang++}
TEST_OUTPUT=${TEST_OUTPUT:-/tmp/miniconsole-wireless-tests}
mkdir -p "$TEST_OUTPUT"
for test in salvage salvage_link room_link partners partners_network block_battle; do
  "$CXX" -std=c++17 -O1 -g -fsanitize=address,undefined "tests/${test}_test.cpp" -o "$TEST_OUTPUT/$test"
  "$TEST_OUTPUT/$test"
done
GFX_DIR=${GFX_DIR:-../libraries/Adafruit_GFX_Library}
for profile in tft oled; do
  profile_flags=
  if [ "$profile" = tft ]; then profile_flags=-DMINICONSOLE_TFT114=1; fi
  for test in wireless_ui salvage_ui partners_ui pine_ui suspend_ui block_battle_ui; do
    "$CXX" -std=c++17 -O1 -g -fsanitize=address,undefined -DARDUINO=10819 \
      -DMINICONSOLE_HOST_TEST=1 -DMINICONSOLE_NO_DOOM=1 $profile_flags \
      -Itests/host -I"$GFX_DIR" "tests/${test}_test.cpp" "$GFX_DIR/Adafruit_GFX.cpp" \
      -o "$TEST_OUTPUT/${profile}_$test"
    "$TEST_OUTPUT/${profile}_$test"
  done
done
