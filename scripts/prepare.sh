#!/usr/bin/env bash
set -euo pipefail

# Build the project for Android and push the binary to the device without running it.

if [[ -z "${ANDROID_NDK_HOME:-}" ]]; then
  echo "ANDROID_NDK_HOME is not set. Please export ANDROID_NDK_HOME to your NDK path." >&2
  exit 1
fi

# Configure and build
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="${ANDROID_NDK_HOME}/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a
make -j"$(nproc)"
cd ..

# Forward QProfiler port (if needed by your setup)
adb forward tcp:62472 tcp:62472 || true

# Push binary to device
adb push build/qprof-bw-logger /data/local/tmp/

echo "Prepare complete. Run './scripts/run.sh' to start profiling on the device."