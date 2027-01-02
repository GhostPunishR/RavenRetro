// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "../registry/registry.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <span>
#include <string>

namespace corvusretro {

enum class CoreState { inactive, loading, ready, running, paused, closing, error };

struct Observation {
    std::string_view system; // Chaîne statique du descripteur.
    std::string content_id;  // Copie indépendante de la durée de vie de la session.
    std::uint64_t frame = 0;
    CoreState state = CoreState::inactive;
};

// Une instance par session. Les appels au cœur sont synchrones et non réentrants.
// Une fermeture attend la fin de l'appel actif. Le propriétaire rejoint les fils
// utilisateurs avant la destruction de l'objet C++.
class CoreSession {
  public:
    CoreSession() = default;
    CoreSession(const CoreSession&) = delete;
    CoreSession& operator=(const CoreSession&) = delete;
    ~CoreSession() { close(); }

    CoreState state() const {
        std::lock_guard lock(mutex_);
        return state_;
    }

    cr_format format() const {
        std::lock_guard lock(mutex_);
        return format_;
    }

    int begin(const cr_core* core, std::uint32_t required = 0) {
        std::lock_guard lock(mutex_);
        if (state_ != CoreState::inactive)
            return CR_BAD_STATE;
        if (const int result = validate_core(core, required); result != CR_OK)
            return result;
        state_ = CoreState::loading;
        core_ = core;
        instance_ = core_->create();
        return instance_ ? CR_OK : fail(CR_CORE_FAILED);
    }

    // L'annulation est possible entre begin et load, sans interruption asynchrone du cœur.
    int cancel() {
        std::lock_guard lock(mutex_);
        if (state_ != CoreState::loading)
            return CR_BAD_STATE;
        release();
        return CR_OK;
    }

    int load(std::span<const std::uint8_t> data, std::string_view content_id) {
        std::lock_guard lock(mutex_);
        if (state_ != CoreState::loading)
            return CR_BAD_STATE;
        if (data.empty() || data.size() > UINT32_MAX || content_id.empty())
            return fail(CR_INVALID);
        content_id_ = content_id;
        const int result =
            core_->load(instance_, data.data(), static_cast<std::uint32_t>(data.size()), &format_);
        if (result != CR_OK)
            return fail(result);
        if (!valid_format())
            return fail(CR_INCOMPATIBLE);
        state_ = CoreState::ready;
        return CR_OK;
    }

    int start() {
        std::lock_guard lock(mutex_);
        if (state_ != CoreState::ready && state_ != CoreState::paused)
            return CR_BAD_STATE;
        state_ = CoreState::running;
        return CR_OK;
    }

    int pause() {
        std::lock_guard lock(mutex_);
        if (state_ != CoreState::running)
            return CR_BAD_STATE;
        state_ = CoreState::paused;
        return CR_OK;
    }

    // L'appelant réserve les buffers jusqu'au retour. Seul CR_OK autorise leur lecture.
    int step(std::uint32_t buttons, std::span<std::uint32_t> pixels,
             std::span<std::int16_t> samples, std::uint32_t& sample_count) {
        std::lock_guard lock(mutex_);
        sample_count = 0;
        if (state_ != CoreState::running)
            return CR_BAD_STATE;
        if (buttons & ~core_->button_mask)
            return CR_INVALID;
        const auto area = format_.width * format_.height;
        if (pixels.size() < area || samples.size() < format_.max_samples)
            return CR_BUFFER;
        if (frame_ == UINT64_MAX)
            return fail(CR_CORE_FAILED);
        cr_frame frame{pixels.data(), area, samples.data(), format_.max_samples, 0};
        const int result = core_->step(instance_, buttons, &frame);
        if (result != CR_OK)
            return fail(result);
        if (frame.pixels != pixels.data() || frame.samples != samples.data() ||
            frame.pixel_capacity != area || frame.sample_capacity != format_.max_samples ||
            frame.sample_count > format_.max_samples || frame.sample_count % 2)
            return fail(CR_BUFFER);
        ++frame_;
        sample_count = frame.sample_count;
        return CR_OK;
    }

    int observe(std::uint32_t address, std::span<std::uint8_t> output,
                Observation& observation) const {
        std::lock_guard lock(mutex_);
        observation = {};
        if (state_ != CoreState::ready && state_ != CoreState::running &&
            state_ != CoreState::paused)
            return CR_BAD_STATE;
        if (!core_->read)
            return CR_UNSUPPORTED;
        if (output.empty())
            return CR_INVALID;
        if (address >= format_.memory_size || output.size() > format_.memory_size - address)
            return CR_BUFFER;
        const auto size = static_cast<std::uint32_t>(output.size());
        if (core_->read(instance_, address, output.data(), size) != size) {
            std::fill(output.begin(), output.end(), 0);
            return CR_BUFFER;
        }
        observation = {core_->system, content_id_, frame_, state_};
        return CR_OK;
    }

    int close() {
        std::lock_guard lock(mutex_);
        release();
        return CR_OK;
    }

  private:
    bool valid_format() const noexcept {
        // Vérifier les capacités en éléments de l'ABI et en octets adressables sur l'hôte.
        constexpr auto max_pixels =
            std::min<std::size_t>(UINT32_MAX, SIZE_MAX / sizeof(std::uint32_t));
        constexpr auto max_audio =
            std::min<std::size_t>(UINT32_MAX, SIZE_MAX / sizeof(std::int16_t));
        return format_.width && format_.height && format_.width <= max_pixels / format_.height &&
               std::isfinite(format_.fps) && format_.fps > 0 && format_.audio_hz &&
               format_.max_samples && format_.max_samples <= max_audio &&
               format_.max_samples % 2 == 0 && bool(format_.memory_size) == bool(core_->read);
    }

    int fail(int result) {
        release();
        state_ = CoreState::error;
        return result;
    }

    void release() {
        state_ = CoreState::closing;
        if (instance_)
            core_->destroy(instance_);
        instance_ = nullptr;
        core_ = nullptr;
        format_ = {};
        frame_ = 0;
        content_id_.clear();
        state_ = CoreState::inactive;
    }

    mutable std::mutex mutex_;
    CoreState state_ = CoreState::inactive;
    const cr_core* core_ = nullptr;
    void* instance_ = nullptr;
    cr_format format_{};
    std::uint64_t frame_ = 0;
    std::string content_id_;
};

} // namespace corvusretro
