// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <android/native_window.h>
#include <cstdint>
#include <memory>

namespace corvusretro {

// Usage séquentiel sur le fil de session. La fenêtre reste valide jusqu'à la
// destruction ou la prochaine ouverture. L'appelant conserve la propriété des pixels.
class Video {
  public:
    Video() noexcept;
    ~Video();
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;

    bool open(ANativeWindow* window, uint32_t width, uint32_t height) noexcept;
    // Une trame peut être sautée si le GPU est occupé. false impose une réouverture.
    bool present(const uint32_t* argb) noexcept;

  private:
    struct Renderer;
    std::unique_ptr<Renderer> renderer_;
};

} // namespace corvusretro
