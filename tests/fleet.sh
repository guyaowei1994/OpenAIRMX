#!/bin/sh
set -eu
cd "$(dirname "$0")"
cjson=${CJSON_DIR:?Set CJSON_DIR to a local cJSON source checkout}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -c "$cjson/cJSON.c" -o "$tmp/json.o"
c++ -std=c++17 -I "$cjson" -I ../OpenAIRMX fleet_test.cpp "$tmp/json.o" -o "$tmp/fleet"
"$tmp/fleet"
