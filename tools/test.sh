#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 tools/catalog.py --check
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
json=${ARDUINOJSON_INCLUDE:-$(find .esphome -type d -path '*/managed_components/bblanchon__arduinojson/src' -print -quit)}
if [[ ! -f "$json/ArduinoJson.h" ]]; then
  echo "Compile any board first, or point ARDUINOJSON_INCLUDE at ArduinoJson 7.4.3 src" >&2
  exit 1
fi
# ESPHome includes directory headers in filesystem order. Each Mac header
# must also compile when included before the rest of the UI.
for header in mac_controls mac_render; do
  printf '#include "firmware/%s.h"\n' "$header" | "${CXX:-c++}" -std=c++17 -I. -x c++ -fsyntax-only -
done
for test in test_ui test_platform; do
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -O1 -I "$json" "tests/$test.cpp" -o "$tmp/$test"
  "$tmp/$test" "$@"
done
