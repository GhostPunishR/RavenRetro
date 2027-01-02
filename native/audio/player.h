// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstdint>
#include <memory>

namespace oboe {
class AudioStream;
}

namespace corvusretro {
struct AudioQueue;

// Ouverture, alimentation et fermeture sur le seul fil d'émulation, hors UI.
class Audio {
  public:
    Audio() = default;
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    ~Audio();

    bool open(uint32_t hz);
    // count compte les valeurs PCM16 individuelles, deux par trame stéréo.
    bool write(const int16_t* stereo, uint32_t count);

  private:
    void close() noexcept;
    std::shared_ptr<AudioQueue> queue_;
    std::shared_ptr<oboe::AudioStream> stream_;
    uint32_t rate_ = 0;
};
} // namespace corvusretro
