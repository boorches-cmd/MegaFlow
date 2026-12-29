#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=${ARDUINO_AVR:-/usr/share/arduino/hardware/arduino/avr}
core=$root/cores/arduino
build=${MEGAFLOW_AVR_BUILD:-$(mktemp -d)}
mkdir -p "$build"
build=$(realpath "$build")
flags=(-mmcu=atmega2560 -DF_CPU=16000000UL -DARDUINO=10819 -DARDUINO_AVR_MEGA2560 -DARDUINO_ARCH_AVR -Os -flto -ffunction-sections -fdata-sections -fstack-usage -I"$core" -I"$root/variants/mega" -I"$root/libraries/EEPROM/src")
cpp=(-std=gnu++11 -fno-exceptions -fno-threadsafe-statics)
objects=()
for f in "$core"/*.c "$core"/*.S; do
  obj="$build/${f##*/}.o"
  avr-gcc "${flags[@]}" -c "$f" -o "$obj"
  objects+=("$obj")
done
for f in "$core"/*.cpp; do
  obj="$build/${f##*/}.o"
  avr-g++ "${flags[@]}" "${cpp[@]}" -c "$f" -o "$obj"
  objects+=("$obj")
done
avr-gcc-ar rcs "$build/core.a" "${objects[@]}"
build_variant(){
  local name=$1 panel=$2
  shift 2
  avr-g++ "${flags[@]}" "${cpp[@]}" -DPANEL="$panel" "$@" -x c++ -c MegaFlowRU7/MegaFlowRU7.ino -o "$build/$name.o"
  avr-g++ -mmcu=atmega2560 -Os -flto -fstack-usage -Wl,--gc-sections,-Map,"$build/$name.map" "$build/$name.o" "$build/core.a" -lm -o "$build/$name.elf"
  avr-size "$build/$name.elf"
}
build_variant USB 0
build_variant ILI9488 9488
build_variant ST7796S 7796
build_variant Optional 9488 -DBUZZER_PIN=44 -DENC1_BUTTON=43
# Timer2/COMPA belongs only to the optional passive buzzer profile.
avr-nm "$build/Optional.elf" >"$build/optional-symbols.txt"
awk '$2 == "T" && $3 == "__vector_13" {found=1} END {exit !found}' "$build/optional-symbols.txt"
avr-nm "$build/ILI9488.elf" >"$build/stock-symbols.txt"
awk '$2 == "T" && $3 == "__vector_13" {found=1} END {exit found}' "$build/stock-symbols.txt"
