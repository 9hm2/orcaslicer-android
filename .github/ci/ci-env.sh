# Sourced by the CI steps: the paths env.sh reads, as setup-tools.sh installed them on the runner.
export ANDROID_SDK_ROOT=${ANDROID_HOME:-/usr/local/lib/android/sdk}
export ANDROID_NDK=$ANDROID_SDK_ROOT/ndk/${NDK_VERSION:-29.0.14206865}
export JAVA_HOME=${JAVA_HOME_17_X64:-$JAVA_HOME}
export ORCA_KEYSTORE=$PWD/hosttools/debug.keystore
export JOBS=${JOBS:-4}
