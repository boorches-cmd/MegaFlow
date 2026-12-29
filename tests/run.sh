#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
(cd MegaFlowRU6_Full && sha256sum -c SHA256SUMS.txt)
g++ -std=c++17 -IMegaFlowRU6_Full/tests/mock MegaFlowRU6_Full/tests/test6.cpp -o "$build/test6"
"$build/test6" >/dev/null
echo 'RU6 regression OK'
for test in test7 storage regulation diagnostics history controls external; do
  g++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -Itests/mock -IMegaFlowRU6_Full/tests/mock "tests/$test.cpp" -o "$build/$test"
  ASAN_OPTIONS=detect_leaks=0 "$build/$test"
done
for variant in 9488 7796; do
  g++ -std=c++17 -DPANEL="$variant" -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -Itests/mock -IMegaFlowRU6_Full/tests/mock tests/display.cpp -o "$build/display"
  ASAN_OPTIONS=detect_leaks=0 "$build/display"
done
for optional in controls buzzer_pins; do
  g++ -std=c++17 -DENC1_BUTTON=43 -DBUZZER_PIN=44 -Itests/mock -IMegaFlowRU6_Full/tests/mock "tests/$optional.cpp" -o "$build/$optional"
  "$build/$optional"
done
