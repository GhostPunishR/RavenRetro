#!/usr/bin/env bash
# Vérification facultative depuis un checkout de confiance, sans récupération réseau.
set -euo pipefail
core=$(realpath "${1:?Indiquer le dépôt RavenCore}")
revision=48cfb55eedbce6b526abcabc5c5d5d7e13e96ca2
if [[ $(git -C "$core" rev-parse HEAD) != "$revision" || -n $(git -C "$core" status --porcelain) ]]; then
    echo "RavenCore doit être propre à la révision $revision." >&2
    exit 1
fi
cd "$(dirname "$0")/.."
mode=${2:-host}
args=(-G Ninja -DCMAKE_BUILD_TYPE=Release)
case "$mode" in
    host) testing=ON ;;
    arm64)
        testing=OFF
        args+=("-DCMAKE_TOOLCHAIN_FILE=${ANDROID_HOME:?}/ndk/28.2.13676358/build/cmake/android.toolchain.cmake"
               -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-27)
        ;;
    *) echo "Cible attendue : host ou arm64." >&2; exit 2 ;;
esac
out="$PWD/build/ravencore/$mode"
cmake -S "$core" -B "$out/core" "${args[@]}" -DRAVENEMU_BUILD_LIBRETRO=OFF -DBUILD_TESTING="$testing"
cmake --build "$out/core" --parallel 2 --target ravenemu_c_api
cmake --install "$out/core" --prefix "$out/package"
if [[ $mode == host ]]; then
    cmake --build "$out/core" --parallel 2 --target ravenemu_c_api_tests
    ctest --test-dir "$out/core" -R '^ravenemu_c_api$' --no-tests=error --output-on-failure
    tools/check-sdk.sh "$out/package"
else
    cmake -S sdk/example -B "$out/example" "${args[@]}"
    cmake --build "$out/example"
    cmake --install "$out/example" --prefix "$out/provider"
    cmake -S tests -B "$out/tests" "${args[@]}" -DRR_TEST_RAVENCORE=ON \
        -DRR_EXAMPLE_PREFIX="$out/provider" -DRavenCore_DIR="$out/package/lib/cmake/RavenCore" \
        -DCMAKE_FIND_ROOT_PATH="$out/provider;$out/package"
    cmake --build "$out/tests" --parallel 2
fi
