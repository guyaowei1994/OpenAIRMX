#!/bin/sh
set -eu
dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -I "$dir/OpenAIRMX" "$dir/tests/protocol_test.cpp" -o "$tmp/protocol_test"
body=$("$tmp/protocol_test")
python3 - "$body" <<'PY'
import hashlib
import json
import sys

# Expected wire format reconstructed from the source audit, with synthetic inputs.
expected = json.dumps({
    'cmdId': 1000, 'time': 1700000000,
    'data': {'power': 1, 'mode': 1, 'cadr': 42, 'lock': 0, 'uv': 1, 'anion': 1},
}, separators=(',', ':'))[1:-1]
assert sys.argv[1] == expected
assert hashlib.md5((expected + ',test-key').encode()).hexdigest() == '5abd82c90b14d314a3cdeefe1c176545'
print('PASS: registration ID, MQTT CONNECT/SUBSCRIBE/PING/PUBLISH/PUBACK/reconnect, command bytes, synthetic MD5 fixture, stale state, delayed reports and DNS')
PY
