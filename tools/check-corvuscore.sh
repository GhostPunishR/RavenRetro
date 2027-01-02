#!/usr/bin/env bash
# Utiliser la même révision que les bibliothèques de l'APK.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
src=${1:-$root/build/corvuscore/source}
"$root/tools/prepare-corvuscore.sh" "$@"
src=$(realpath "$src")
cd "$root"
out=build/corvuscore/host
CXX="${HOST_CXX:-g++-14}" cmake -S "$src" -B "$out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DRAVENHYBRIDE_BUILD_TOOLCHAIN_PROBE=OFF -DBUILD_TESTING=ON
cmake --build "$out" --target cgb_sdk_test --parallel 2
ctest --test-dir "$out" -R '^cgb_sdk$' --no-tests=error --output-on-failure
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -no-pie \
    -fno-sanitize-recover=all -Isdk/include -Inative/core-host -I"$src/sdk/include" \
    tests/integration/corvuscore_test.cpp native/core-host/registry/corvuscore.cpp \
    "$out/sdk/libraven_cgb_sdk.a" "$out/cores/cgb/libraven_cgb.a" -o "$out/corvuscore_test"
ASAN_OPTIONS=detect_leaks=1 "$out/corvuscore_test" build/corvuscore/Controle.gbc
