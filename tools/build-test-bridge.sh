#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
ndk=${1:?Chemin du NDK requis}
jdk=${2:?Chemin du JDK requis}
output=${3:?Dossier de sortie requis}
mkdir -p "$output"
cargo build --manifest-path rust/Cargo.toml --locked --target-dir build/host
bin="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
"$bin/clang" --target=x86_64-linux-gnu -std=c11 -fPIC -Wall -Wextra -Werror -Isdk/include \
    -c sdk/example/example.c -o "$output/example.o"
"$bin/clang++" -DCR_SDK_TEST -Isdk/include -Isdk/example "$output/example.o" \
    --target=x86_64-linux-gnu -std=c++2c -fPIC -shared -Wall -Wextra -Werror \
    -I"$jdk/include" -I"$jdk/include/linux" \
    native/jni/bridge.cpp native/jni/synthetic.cpp native/jni/abi_probe.cpp tests/toolchain/device_stubs.cpp \
    build/host/debug/libcorvusretro_validation.a -Wl,-z,defs -ldl -lpthread -o "$output/libcorvusretro.so"
