#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cargo fmt --manifest-path rust/Cargo.toml --all --check
cargo clippy --manifest-path rust/Cargo.toml --all-targets --locked -- -D warnings
cargo test --manifest-path rust/Cargo.toml --locked
cargo build --manifest-path rust/Cargo.toml --locked --target-dir build/host
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    -Inative/jni tests/toolchain/abi_test.cpp native/jni/abi_probe.cpp \
    build/host/debug/libcorvusretro_validation.a -lpthread -ldl -o build/host/abi_test
build/host/abi_test
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/toolchain/landscape_test.cpp native/graphics/presentation/landscape.cpp \
    -o build/host/landscape_test
build/host/landscape_test
