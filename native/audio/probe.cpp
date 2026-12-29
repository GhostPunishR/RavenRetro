#include <aaudio/AAudio.h>

#include <chrono>
#include <cstdint>
#include <thread>

namespace {
constexpr int channels = 2;

aaudio_result_t play_silence(AAudioStream* stream) noexcept {
    using namespace std::chrono_literals;
    using Clock = std::chrono::steady_clock;
    constexpr int frames = 256;
    constexpr std::int16_t silence[frames * channels]{};
    const auto start = AAudioStream_requestStart(stream);
    if (start != AAUDIO_OK) {
        return start;
    }

    // Une écriture réussie peut ne remplir que le tampon côté application.
    // Attendre que le périphérique consomme réellement des trames.
    const auto deadline = Clock::now() + 1s;
    bool submitted = false;
    while (Clock::now() < deadline) {
        const auto written = AAudioStream_write(stream, silence, frames, 20'000'000);
        if (written < 0) {
            return written;
        }
        submitted = submitted || written > 0;
        if (submitted && AAudioStream_getFramesRead(stream) > 0) {
            return AAUDIO_OK;
        }
        if (written == 0) {
            std::this_thread::sleep_for(1ms);
        }
    }
    return AAUDIO_ERROR_TIMEOUT;
}
} // namespace

int audio_probe() noexcept {
    AAudioStreamBuilder* builder = nullptr;
    const auto created = AAudio_createStreamBuilder(&builder);
    if (created != AAUDIO_OK) {
        return created;
    }
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setChannelCount(builder, channels);
    AAudioStream* stream = nullptr;
    const auto opened = AAudioStreamBuilder_openStream(builder, &stream);
    AAudioStreamBuilder_delete(builder);
    if (opened != AAUDIO_OK) {
        return opened;
    }

    const auto result = play_silence(stream);
    const auto closed = AAudioStream_close(stream);
    return result == AAUDIO_OK ? closed : result;
}
