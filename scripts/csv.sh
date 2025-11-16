#!/usr/bin/env bash
set -euo pipefail

# Manage CSV logs on an Android device via adb.
# Usage:
#   bash scripts/csv.sh pull-all      # Pull all device CSVs
#   bash scripts/csv.sh pull-latest   # Pull most recent CSV
#   bash scripts/csv.sh clean-device  # Remove all device CSVs

# Config
DEVICE_DIR="/data/local/tmp/csv"
DEST_DIR="./device_csv"

cmd="${1:-}"

usage() {
  echo "Usage: bash scripts/csv.sh {pull-all|pull-latest|clean-device}" >&2
}

ensure_adb() {
  command -v adb >/dev/null 2>&1 || { echo "adb not found in PATH" >&2; exit 1; }
}

pull_all() {
  ensure_adb
  # List files; tolerate no-match
  local files
  files=$(adb shell "ls -1 ${DEVICE_DIR}/*.csv 2>/dev/null" | tr -d '\r' || true)
  if [[ -z "${files}" ]]; then
    echo "No CSV files on device in ${DEVICE_DIR}" >&2
    return 0
  fi
  mkdir -p "${DEST_DIR}"
  # Pull each file
  while IFS= read -r f; do
    [[ -z "${f}" ]] && continue
    echo "Pulling ${f} -> ${DEST_DIR}/"
    adb pull "${f}" "${DEST_DIR}/" >/dev/null
  done <<< "${files}"
  echo "Done. Pulled to ${DEST_DIR}";
}

pull_latest() {
  ensure_adb
  local latest
  latest=$(adb shell "ls -1t ${DEVICE_DIR}/*.csv 2>/dev/null | head -n 1" | tr -d '\r' || true)
  if [[ -z "${latest}" ]]; then
    echo "No CSV files on device in ${DEVICE_DIR}" >&2
    return 0
  fi
  mkdir -p "${DEST_DIR}"
  echo "Pulling latest ${latest} -> ${DEST_DIR}/"
  adb pull "${latest}" "${DEST_DIR}/" >/dev/null
  echo "Done. Pulled to ${DEST_DIR}";
}

clean_device() {
  ensure_adb
  adb shell "rm -f ${DEVICE_DIR}/*.csv 2>/dev/null || true"
  echo "Device CSVs removed from ${DEVICE_DIR}";
}

case "${cmd}" in
  pull-all)
    pull_all;;
  pull-latest)
    pull_latest;;
  clean-device)
    clean_device;;
  *)
    usage; exit 1;;
 esac
