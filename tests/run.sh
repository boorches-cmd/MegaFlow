#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
if [[ -d MegaFlowRU6_Full ]]; then
  (cd MegaFlowRU6_Full && sha256sum -c SHA256SUMS.txt)
  g++ -std=c++17 -IMegaFlowRU6_Full/tests/mock MegaFlowRU6_Full/tests/test6.cpp -o "$build/test6"
  "$build/test6" >/dev/null
  echo 'RU6 regression OK'
else
  echo 'RU6 regression requires the original MegaFlowRU6_Full checkout'
fi
for test in test7 storage regulation diagnostics history controls power_cycle buzzer_pins power_outputs valve_relay flame pump_encoder; do
  g++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -Itests/mock "tests/$test.cpp" -o "$build/$test"
  ASAN_OPTIONS=detect_leaks=0 "$build/$test"
done
for variant in 9488 7796; do
  for test in display pump_encoder; do
    g++ -std=c++17 -DPANEL="$variant" -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -Itests/mock "tests/$test.cpp" -o "$build/$test"
    ASAN_OPTIONS=detect_leaks=0 "$build/$test"
  done
done
