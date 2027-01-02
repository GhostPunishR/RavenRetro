cmake_minimum_required(VERSION 3.22.1)
project(RavenRetro LANGUAGES CXX)
if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "ABI attendue : arm64-v8a")
endif()

set(RUST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../rust")
set(ARCHIVE "${CMAKE_CURRENT_BINARY_DIR}/cargo/aarch64-linux-android/release/libraven_validation.a")
find_program(CARGO cargo REQUIRED)
add_custom_command(OUTPUT "${ARCHIVE}"
    COMMAND "${CARGO}" build --locked --release --target aarch64-linux-android
            --target-dir "${CMAKE_CURRENT_BINARY_DIR}/cargo"
    WORKING_DIRECTORY "${RUST_DIR}"
    DEPENDS ../rust-toolchain.toml ../rust/Cargo.toml ../rust/Cargo.lock
            ../rust/validation/Cargo.toml ../rust/validation/src/lib.rs
    VERBATIM)

set(SHADER_TOOLS "${CMAKE_ANDROID_NDK}/shader-tools/linux-x86_64")
add_custom_command(OUTPUT probe.spv
    COMMAND "${SHADER_TOOLS}/glslc" --target-env=vulkan1.0
            "${CMAKE_CURRENT_SOURCE_DIR}/graphics/shaders/probe.vert" -o probe.spv
    COMMAND "${SHADER_TOOLS}/spirv-val" --target-env vulkan1.0 probe.spv
    DEPENDS graphics/shaders/probe.vert VERBATIM)

add_library(raven SHARED jni/bridge.cpp jni/abi_probe.cpp audio/probe.cpp graphics/vulkan/probe.cpp
    jni/synthetic.cpp graphics/presentation/landscape.cpp "${ARCHIVE}" probe.spv)
target_compile_options(raven PRIVATE -std=c++2c -Wall -Wextra -Werror -fvisibility=hidden)
target_link_options(raven PRIVATE -Wl,--exclude-libs,ALL)
target_link_libraries(raven PRIVATE "${ARCHIVE}" aaudio vulkan log android)

# Le fournisseur de conformité reste réservé au diagnostic de développement.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    enable_language(C)
    add_subdirectory(../sdk/example sdk-example EXCLUDE_FROM_ALL)
    target_link_libraries(raven PRIVATE rr_example)
    target_include_directories(raven PRIVATE ../sdk/include ../sdk/example)
    target_compile_definitions(raven PRIVATE RR_SDK_TEST)
endif()

option(RR_HYBRIDE "Intégrer RavenHybride CGB" ON)
if(RR_HYBRIDE)
    find_package(oboe REQUIRED CONFIG)
    set(HYBRIDE "${CMAKE_CURRENT_SOURCE_DIR}/../build/hybride")
    if(NOT EXISTS "${HYBRIDE}/include/ravenhybride/cgb.h")
        message(FATAL_ERROR "Exécuter tools/prepare-hybride.sh avant Gradle")
    endif()
    target_sources(raven PRIVATE jni/game.cpp graphics/vulkan/player.cpp audio/player.cpp
        core-host/registry/hybride.cpp)
    target_include_directories(raven PRIVATE ../sdk/include "${HYBRIDE}/include")
    target_link_libraries(raven PRIVATE oboe::oboe
        "${HYBRIDE}/android/sdk/libraven_cgb_sdk.a"
        "${HYBRIDE}/android/cores/cgb/libraven_cgb.a")
endif()
