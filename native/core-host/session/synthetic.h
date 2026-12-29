#pragma once

#include <cstdint>
#include <limits>

namespace raven {

// Accès sérialisé par le moniteur de SyntheticHost. Aucune adresse ne traverse JNI.
struct Session {
    std::int64_t id = 0;
    bool running = false;
    unsigned frame = 0;

    void set_running(bool active) noexcept {
        if (active && !running)
            ++frame;
        running = active;
    }
};

class Sessions {
  public:
    std::int64_t create() noexcept {
        if (last_id == std::numeric_limits<std::int64_t>::max())
            return 0;
        for (auto& session : slots) {
            if (session.id == 0) {
                session.id = ++last_id;
                return session.id;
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
    // Capacité bornée sans allocation, même lors de la superposition de deux activités.
    Session slots[8]{};
    std::int64_t last_id = 0;
};

} // namespace raven
