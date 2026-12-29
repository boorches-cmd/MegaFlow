#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=${ARDUINO_AVR:-/usr/share/arduino/hardware/arduino/avr}
core=$root/cores/arduino
build=$(mktemp -d)
flags=(-mmcu=atmega2560 -DF_CPU=16000000UL -DARDUINO=10819 -DARDUINO_AVR_MEGA2560 -DARDUINO_ARCH_AVR -Os -flto -ffunction-sections -fdata-sections -I"$core" -I"$root/variants/mega" -I"$root/libraries/EEPROM/src")
cpp=(-std=gnu++11 -fno-exceptions -fno-threadsafe-statics)
for f in "$core"/*.c "$core"/*.S; do
  avr-gcc "${flags[@]}" -c "$f" -o "$build/${f##*/}.o"
done
for f in "$core"/*.cpp; do
  avr-g++ "${flags[@]}" "${cpp[@]}" -c "$f" -o "$build/${f##*/}.o"
done
avr-gcc-ar rcs "$build/core.a" "$build"/*.o
for panel in 0 9488 7796; do
  avr-g++ "${flags[@]}" "${cpp[@]}" -DPANEL="$panel" -x c++ -c MegaFlowRU7/MegaFlowRU7.ino -o "$build/sketch.o"
  avr-g++ -mmcu=atmega2560 -Os -flto -Wl,--gc-sections "$build/sketch.o" "$build/core.a" -lm -o "$build/$panel.elf"
  avr-size "$build/$panel.elf"
done
