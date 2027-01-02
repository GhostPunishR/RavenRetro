// SPDX-License-Identifier: AGPL-3.0-only
#include "player.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <oboe/Oboe.h>

namespace corvusretro {
// Une file par flux, détenue aussi par Oboe. Aucun rappel ne référence la session.
// Un producteur et un consommateur publient chacun leur propre curseur.
struct AudioQueue final : oboe::AudioStreamDataCallback, oboe::AudioStreamErrorCallback {
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    static constexpr uint32_t capacity = 4096; // 2048 paires, environ 43 ms à 48 kHz
    std::array<int16_t, capacity> samples{};
    std::atomic<uint32_t> head{0}, tail{0};
    std::atomic<oboe::Result> error{oboe::Result::OK};
    const uint32_t threshold;
    bool priming = true;

    // Environ 20 ms de réserve au démarrage ou après une rupture de cadence.
    explicit AudioQueue(uint32_t hz) : threshold(std::min(capacity / 2, (hz / 50) * 2)) {}

    void push(const int16_t* input, uint32_t count) noexcept {
        const auto pos = head.load(std::memory_order_relaxed);
        const auto used = pos - tail.load(std::memory_order_acquire);
        // En cas de saturation, ignorer l'excédent sans déplacer la tête de lecture.
        const auto n = std::min(count, capacity - used);
        const auto offset = pos % capacity;
        const auto first = std::min(n, capacity - offset);
        std::copy_n(input, first, samples.data() + offset);
        std::copy_n(input + first, n - first, samples.data());
        head.store(pos + n, std::memory_order_release);
    }

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream*, void* data,
                                          int32_t frames) noexcept override {
        if (!data || frames <= 0)
            return oboe::DataCallbackResult::Stop;
        auto* output = static_cast<int16_t*>(data);
        const auto requested = static_cast<uint32_t>(frames) * 2;
        const auto pos = tail.load(std::memory_order_relaxed);
        const auto used = head.load(std::memory_order_acquire) - pos;
        const auto n = priming && used < threshold ? 0u : std::min(used, requested);
        const auto offset = pos % capacity;
        const auto first = std::min(n, capacity - offset);
        std::copy_n(samples.data() + offset, first, output);
        std::copy_n(samples.data(), n - first, output + first);
        std::fill_n(output + n, requested - n, 0);
        priming = n < requested;
        tail.store(pos + n, std::memory_order_release);
        return oboe::DataCallbackResult::Continue;
    }

    bool onError(oboe::AudioStream*, oboe::Result result) noexcept override {
        // Le fil d'émulation est seul responsable de la fermeture et de la réouverture.
        error.store(result, std::memory_order_release);
        return true;
    }
};

Audio::~Audio() { close(); }

void Audio::close() noexcept {
    if (stream_) {
        stream_->requestStop();
        stream_->close();
        stream_.reset();
    }
    queue_.reset();
}

bool Audio::open(uint32_t hz) {
    close();
    if (!hz || hz > INT32_MAX)
        return false;

    queue_ = std::make_shared<AudioQueue>(hz);
    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
        ->setUsage(oboe::Usage::Game)
        ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
        ->setSharingMode(oboe::SharingMode::Shared)
        ->setSampleRate(static_cast<int32_t>(hz))
        ->setSampleRateConversionQuality(oboe::SampleRateConversionQuality::Medium)
        ->setFormat(oboe::AudioFormat::I16)
        ->setFormatConversionAllowed(true)
        ->setChannelCount(2)
        ->setDataCallback(queue_)
        ->setErrorCallback(queue_);
    if (builder.openStream(stream_) != oboe::Result::OK || !stream_ ||
        stream_->getFormat() != oboe::AudioFormat::I16 || stream_->getChannelCount() != 2 ||
        stream_->getSampleRate() != static_cast<int32_t>(hz) ||
        stream_->requestStart() != oboe::Result::OK) {
        close();
        return false;
    }
    rate_ = hz;
    return true;
}

bool Audio::write(const int16_t* stereo, uint32_t count) {
    if (!stream_ || (count && !stereo) || (count & 1))
        return false;
    const auto error = queue_->error.load(std::memory_order_acquire);
    if (error == oboe::Result::ErrorDisconnected) {
        if (!open(rate_))
            return false;
    } else if (error != oboe::Result::OK) {
        return false;
    }
    if (count)
        queue_->push(stereo, count);
    return true;
}
} // namespace corvusretro
