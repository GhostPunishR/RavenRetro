#!/usr/bin/env bash
# Utiliser la même révision que les bibliothèques de l'APK.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
src=${1:-$root/build/hybride/source}
"$root/tools/prepare-hybride.sh" "$@"
src=$(realpath "$src")
cd "$root"
out=build/hybride/host
CXX="${HOST_CXX:-g++-14}" cmake -S "$src" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DRAVENHYBRIDE_BUILD_TOOLCHAIN_PROBE=OFF -DBUILD_TESTING=ON
cmake --build "$out" --target cgb_sdk_test --parallel 2
ctest --test-dir "$out" -R '^cgb_sdk$' --no-tests=error --output-on-failure
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie \
    -fno-sanitize-recover=all -Isdk/include -Inative/core-host -I"$src/sdk/include" \
    tests/integration/hybride_test.cpp native/core-host/registry/hybride.cpp \
    "$out/sdk/libraven_cgb_sdk.a" "$out/cores/cgb/libraven_cgb.a" -o "$out/hybride_test"
ASAN_OPTIONS=detect_leaks=1 "$out/hybride_test" build/hybride/Controle.gbc
