#!/usr/bin/env bash
set -euo pipefail

# Run qprof-bw-logger on device with proper environment.
# Usage: ./scripts/run.sh [--stdout]

ECHO_FLAG=""
if [[ "${1:-}" == "--stdout" ]]; then
  ECHO_FLAG="--stdout"
fi

# Ensure label file exists with a default value
adb shell 'mkdir -p /data/local/tmp && echo -n "idle" > /data/local/tmp/label' >/dev/null 2>&1 || true

# Run the binary; it will create csv/qprof_<timestamp>.csv under /data/local/tmp
adb shell "export QMONITOR_BACKEND_LIB_PATH=/vendor/qprof/backends; \
  export LD_LIBRARY_PATH=\$LD_LIBRARY_PATH:/vendor/qprof/libs/; \
  cd /data/local/tmp; \
  ./qprof-bw-logger ${ECHO_FLAG}"