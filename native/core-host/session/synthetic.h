#pragma once

#ifdef CR_SDK_TEST
#include "core_session.h"
#include <example.h>
#endif
#include <cstdint>
#include <limits>

namespace corvusretro {

// Accès sérialisé par le moniteur de SyntheticHost. Aucune adresse ne traverse JNI.
struct Session {
    std::int64_t id = 0;
    unsigned frame = 0;
#ifdef CR_SDK_TEST
    CoreSession core;

    bool open() {
        Registry registry;
        constexpr uint8_t input[] = {'C', 'R', 42};
        return registry.add(cr_example()) == CR_OK &&
               core.begin(registry.find("example"), CR_CAP_OBSERVATION) == CR_OK &&
               core.load(input, "horizon") == CR_OK;
    }

    bool running() const { return core.state() == CoreState::running; }

    bool set_running(bool active) {
        if (active == running())
            return true;
        if (!active)
            return core.pause() == CR_OK;

        // Un pas par reprise. Une nouvelle surface réaffiche la même trame.
        uint32_t pixels[4], count = 0;
        int16_t samples[1600];
        Observation observed;
        uint8_t memory[4]{};
        if (core.start() != CR_OK || core.step(0, pixels, samples, count) != CR_OK ||
            count != 1600 || core.observe(0, memory, observed) != CR_OK ||
            observed.frame != uint64_t(frame) + 1 || memory[0] != 42 ||
            memory[1] != uint8_t(observed.frame) || memory[3] != 0xA5 ||
            pixels[0] != (0xFF2A0000u | (uint32_t(memory[1]) << 8)))
            return false;
        frame = static_cast<unsigned>(observed.frame);
        return true;
    }
#else
    bool active_ = false;
    bool open() const { return true; }
    bool running() const { return active_; }
    bool set_running(bool active) {
        if (active && !active_)
            ++frame;
        active_ = active;
        return true;
    }
#endif

    void close() {
#ifdef CR_SDK_TEST
        core.close();
#else
        active_ = false;
#endif
        id = 0;
        frame = 0;
    }
};

class Sessions {
  public:
    std::int64_t create() {
        if (last_id == std::numeric_limits<std::int64_t>::max())
            return 0;
        for (auto& session : slots) {
            if (session.id == 0) {
                try {
                    if (session.open()) {
                        session.id = ++last_id;
                        return session.id;
                    }
                } catch (...) {
                    // Libérer aussi le cœur si la copie de l'identifiant a échoué.
                }
                session.close();
                return 0;
            }
        }
        return 0;
    }

    Session* find(std::int64_t id) noexcept {
        if (id <= 0)
            return nullptr;
        for (auto& session : slots) {
            if (session.id == id)
                return &session;
        }
        return nullptr;
    }

  private:
    // Nombre de sessions borné, même lors de la superposition de deux activités.
    Session slots[8]{};
    std::int64_t last_id = 0;
};

} // namespace corvusretro
