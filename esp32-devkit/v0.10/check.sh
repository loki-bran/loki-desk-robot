#!/bin/sh
# Syntax-check the sketch with no board and no Arduino IDE.
#   ./check.sh       dev-kit column (pins.h default)
#   ./check.sh s3    S3 column, which is supposed to fail
set -e
col="${1:-devkit}"
if [ "$col" = "s3" ]; then
  g++ -std=c++17 -fsyntax-only -Istubs -include stubs/Arduino.h -DLOKI_BOARD=2 -x c++ loki_sensors.ino
else
  g++ -std=c++17 -fsyntax-only -Istubs -include stubs/Arduino.h -x c++ loki_sensors.ino
fi
echo "syntax ok ($col column)"
