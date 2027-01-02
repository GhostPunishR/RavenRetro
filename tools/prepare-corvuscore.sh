#!/usr/bin/env bash
set -euo pipefail
out="$(cd "$(dirname "$0")/.." && pwd)/build/corvuscore"
revision=634de201b303c0905781c71b588eb2c714ccf304
mkdir -p "$out"
if [[ $# == 0 && ! -d "$out/source" ]]; then
    git clone --no-checkout https://github.com/CorvusSoftware/CorvusCore.git "$out/source"
    git -C "$out/source" checkout --detach "$revision"
fi
src=$(realpath "${1:-$out/source}")
if [[ $(git -C "$src" rev-parse HEAD) != "$revision" || -n $(git -C "$src" status --porcelain) ]]; then
    echo "CorvusCore attendu à $revision avec arbre propre." >&2
    exit 1
fi
cmake -S "$src" -B "$out/android" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="${ANDROID_HOME:?}/ndk/28.2.13676358/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-27 -DANDROID_STL=c++_shared \
    -DBUILD_TESTING=OFF
cmake --build "$out/android" --target raven_cgb_sdk --parallel 2
mkdir -p "$out/include/ravenhybride"
cp "$src/sdk/include/ravenhybride/cgb.h" "$out/include/ravenhybride/"
