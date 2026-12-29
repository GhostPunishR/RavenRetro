#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
ndk=${1:?Chemin du NDK requis}
jdk=${2:?Chemin du JDK requis}
output=${3:?Dossier de sortie requis}
mkdir -p "$output"
cargo build --manifest-path rust/Cargo.toml --locked --target-dir build/host
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++" \
    --target=x86_64-linux-gnu -std=c++2c -fPIC -shared -Wall -Wextra -Werror \
    -I"$jdk/include" -I"$jdk/include/linux" \
    native/jni/bridge.cpp native/jni/synthetic.cpp native/jni/abi_probe.cpp tests/toolchain/device_stubs.cpp \
    build/host/debug/libraven_validation.a -Wl,-z,defs -ldl -lpthread -o "$output/libraven.so"
