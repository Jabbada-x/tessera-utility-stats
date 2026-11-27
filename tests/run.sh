#!/usr/bin/env bash
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
if [[ -n "${ARDUINOJSON_HEADER:-}" ]]; then
  cp "$ARDUINOJSON_HEADER" "$work/ArduinoJson.h"
else
  curl -fsSL https://github.com/bblanchon/ArduinoJson/releases/download/v7.4.2/ArduinoJson-v7.4.2.h -o "$work/ArduinoJson.h"
fi
echo "a05ac98f4481d2398c103ca5ffcce8e2fcd7fa2fa1d8d9f38d5757454f448d97  $work/ArduinoJson.h" | sha256sum -c -
g++ -std=c++17 -Wall -Wextra -Werror -I"$work" -Itests/host tests/host_test.cpp components/utility_stats/utility_stats.cpp -o "$work/test"
"$work/test"
g++ -std=c++17 -Wall -Wextra -Werror -I"$work" -Itests/host tests/balance_test.cpp components/utility_stats/utility_stats.cpp -o "$work/balance"
"$work/balance" tests/balance.json
if [[ -n "${UTILITY_REPLAY:-}" ]]; then "$work/balance" "$UTILITY_REPLAY"; fi
