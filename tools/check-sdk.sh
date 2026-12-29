#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build="$PWD/build/sdk"
flags="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake -S sdk/example -B "$build/example" -G Ninja -DCMAKE_C_FLAGS="$flags -Wall -Wextra -Werror"
cmake --build "$build/example"
cmake --install "$build/example" --prefix "$build/provider"
tests="$build/tests"
options=(-DRR_TEST_RAVENCORE=OFF)
if [[ $# -eq 1 ]]; then
    tests="$build/with-gbc"
    options=(-DRR_TEST_RAVENCORE=ON "-DRavenCore_DIR=$(realpath "$1")/lib/cmake/RavenCore")
    test -f "$1/lib/cmake/RavenCore/RavenCoreConfig.cmake"
elif [[ $# -gt 1 ]]; then
    echo "Usage: $0 [préfixe RavenCore installé]" >&2
    exit 2
fi
cmake -S tests -B "$tests" -G Ninja -DRR_EXAMPLE_PREFIX="$build/provider" \
    -DCMAKE_CXX_FLAGS="$flags" -DCMAKE_EXE_LINKER_FLAGS=-no-pie "${options[@]}"
cmake --build "$tests"
ASAN_OPTIONS=detect_leaks=1 ctest --test-dir "$tests" --output-on-failure --no-tests=error
