// SPDX-License-Identifier: AGPL-3.0-only
#include "../audio/player.h"
#include "../core-host/registry/corvuscore.h"
#include "../core-host/session/core_session.h"
#include "../graphics/vulkan/player.h"
#include <android/native_window_jni.h>
#include <chrono>
#include <thread>
#include <vector>

namespace {
using namespace corvusretro;
using Clock = std::chrono::steady_clock;
constexpr int video_error = -8, audio_error = -9;

// Une seule session interactive par processus, protégée par le moniteur GameHost.
struct Game {
    CoreSession core;
    std::vector<uint32_t> pixels;
    std::vector<int16_t> pcm;
    std::unique_ptr<ANativeWindow, decltype(&ANativeWindow_release)> window{nullptr,
                                                                            ANativeWindow_release};
    std::unique_ptr<Video> video;
    std::unique_ptr<Audio> audio;
    Clock::duration period{};
    Clock::time_point deadline{};
    bool drawn = false;

    int load(std::span<const uint8_t> bytes) {
        Registry registry;
        if (registry.add(corvuscore_cgb()) != CR_OK ||
            core.begin(registry.find("corvuscore-cgb")) != CR_OK)
            return CR_INCOMPATIBLE;
        const int result = core.load(bytes, "document");
        if (result != CR_OK)
            return result;
        const auto format = core.format();
        pixels.resize(format.width * format.height);
        pcm.resize(format.max_samples);
        period = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1 / format.fps));
        return CR_OK;
    }

    int bind(JNIEnv* env, jobject surface, bool running) {
        audio.reset();
        if (core.state() == CoreState::running)
            core.pause();
        video.reset();
        window.reset();
        if (!surface)
            return CR_OK;
        window.reset(ANativeWindow_fromSurface(env, surface));
        if (!window)
            return video_error;
        const auto format = core.format();
        video = std::make_unique<Video>();
        if (!video->open(window.get(), format.width, format.height))
            return video_error;
        if (drawn && !video->present(pixels.data()))
            return video_error;
        if (!running)
            return CR_OK;
        audio = std::make_unique<Audio>();
        if (!audio->open(format.audio_hz))
            return audio_error;
        deadline = Clock::now();
        return core.start();
    }

    int tick(uint32_t pressed) {
        if (!audio || !video)
            return CR_BAD_STATE;
        uint32_t count = 0;
        const int result = core.step(pressed, pixels, pcm, count);
        if (result != CR_OK)
            return result;
        drawn = true;
        if (!audio->write(pcm.data(), count))
            return audio_error;
        if (!video->present(pixels.data()))
            return video_error;
        // Aucun rattrapage en rafale après une interruption.
        deadline = std::max(deadline + period, Clock::now());
        std::this_thread::sleep_until(deadline);
        return CR_OK;
    }
};
std::unique_ptr<Game> game;
jlong generation = 0;
} // namespace

extern "C" JNIEXPORT jlong JNICALL Java_io_github_corvussoftware_corvusretro_GameHost_open(
    JNIEnv* env, jobject, jbyteArray rom) noexcept {
    try {
        if (game || generation == INT64_MAX)
            return CR_BAD_STATE;
        const auto size = rom ? env->GetArrayLength(rom) : 0;
        if (size < 32768 || size > 8388608)
            return CR_LOAD_FAILED;
        std::vector<uint8_t> bytes(size);
        env->GetByteArrayRegion(rom, 0, size, reinterpret_cast<jbyte*>(bytes.data()));
        if (env->ExceptionCheck())
            return CR_INVALID;
        auto next = std::make_unique<Game>();
        const int result = next->load(bytes);
        if (result != CR_OK)
            return result;
        game = std::move(next);
        return ++generation;
    } catch (...) {
        return CR_CORE_FAILED;
    }
}

extern "C" JNIEXPORT jint JNICALL Java_io_github_corvussoftware_corvusretro_GameHost_bind(
    JNIEnv* env, jobject, jlong id, jobject surface, jboolean running) noexcept {
    try {
        return game && generation == id ? game->bind(env, surface, running == JNI_TRUE)
                                        : CR_BAD_STATE;
    } catch (...) {
        return CR_CORE_FAILED;
    }
}

extern "C" JNIEXPORT jint JNICALL Java_io_github_corvussoftware_corvusretro_GameHost_tick(
    JNIEnv*, jobject, jlong id, jint buttons) noexcept {
    try {
        return game && generation == id ? game->tick(buttons) : CR_BAD_STATE;
    } catch (...) {
        return CR_CORE_FAILED;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_corvussoftware_corvusretro_GameHost_close(JNIEnv*, jobject, jlong id) noexcept {
    if (generation == id)
        game.reset();
}
