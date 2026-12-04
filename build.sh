#!/bin/sh
set -eu
project=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
output=${1:-"$project/build"}
cli=${ARDUINO_CLI:-arduino-cli}
if ! command -v "$cli" >/dev/null; then
  echo '缺少 Arduino CLI，无法编译 ESP32-S3。' >&2
  exit 2
fi
if ! "$cli" core list | awk '$1 == "esp32:esp32" && $2 == "3.3.12" { found=1 } END { exit !found }'; then
  echo '缺少已锁定的 ESP32 平台 esp32:esp32@3.3.12。' >&2
  exit 2
fi
if [ "${OPENAIRMX_PROFILE:-lab}" = a3s ]; then
  set -- --build-property 'compiler.cpp.extra_flags=-DOPENAIRMX_REAL_A3S'
else
  set --
fi
"$cli" compile "$@" --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,FlashMode=qio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB' --output-dir "$output" "$project/OpenAIRMX"
