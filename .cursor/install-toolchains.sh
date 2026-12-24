#!/usr/bin/env bash
set -euo pipefail

# Idempotent toolchain install for Nanogram cloud agents.
if ! command -v rustc >/dev/null; then
  curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
fi
if ! command -v psql >/dev/null; then
  sudo apt-get update
  sudo apt-get install -y postgresql postgresql-contrib protobuf-compiler
fi
if [ ! -d /opt/android-sdk ]; then
  echo "Android SDK is expected at /opt/android-sdk on this image."
fi
if command -v emulator >/dev/null; then
  emulator -accel-check || true
fi
