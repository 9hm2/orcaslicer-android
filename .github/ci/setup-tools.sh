#!/bin/bash
# The tools of README "Building from source" on the runner: NDK, build-tools, platform and CMake of the Android SDK,
# CMake >= 3.28 and Ninja in hosttools/pyenv, GNU m4.
set -e
source "$(dirname "$0")/ci-env.sh"
SDKM=$ANDROID_SDK_ROOT/cmdline-tools/latest/bin/sdkmanager
yes | $SDKM --sdk_root=$ANDROID_SDK_ROOT --licenses >/dev/null || true
$SDKM --sdk_root=$ANDROID_SDK_ROOT "ndk;$(basename $ANDROID_NDK)" "build-tools;34.0.0" "platforms;android-34" "cmake;3.22.1" \
  | grep -v "^\[" | tail -5
test -d $ANDROID_NDK
sudo apt-get install -y -qq m4 zip >/dev/null
python3 -m venv hosttools/pyenv
hosttools/pyenv/bin/pip install -q "cmake>=3.28,<4" ninja
hosttools/pyenv/bin/cmake --version | head -1
