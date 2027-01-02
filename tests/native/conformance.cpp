// SPDX-License-Identifier: AGPL-3.0-only
#include "session/core_session.h"
#include "session/synthetic.h"
#include <example.h>

#include <array>
#include <cassert>
#include <limits>
#include <semaphore>
#include <thread>

namespace {
using namespace corvusretro;

constexpr std::array<uint8_t, 3> input{'C', 'R', 42};
struct Buffers {
    std::array<uint32_t, 4> pixels{};
    std::array<int16_t, 1600> samples{};
    uint32_t count = 0;
};

void android_sessions() {
    Sessions sessions;
    for (unsigned i = 0; i < 10000; ++i) {
        const auto id = sessions.create();
        auto* session = sessions.find(id);
        assert(session && !session->running() && session->frame == 0);
        assert(session->set_running(true) && session->set_running(true));
        assert(session->running() && session->frame == 1);
        assert(session->set_running(false) && !session->running());
        assert(session->set_running(true) && session->frame == 2);
        session->close();
        assert(!sessions.find(id));
    }
}

void registration() {
    Registry registry;
    assert(registry.add(nullptr) == CR_INVALID);
    assert(registry.add(cr_example()) == CR_OK);
    assert(registry.add(cr_example()) == CR_INVALID);
    assert(registry.add(cr_example_basic()) == CR_OK);
    assert(registry.find("example") == cr_example());
    assert(!registry.find("example.gbc"));
    auto bad = *cr_example();
    bad.id = "invalid";
    ++bad.abi_version;
    assert(registry.add(&bad) == CR_INCOMPATIBLE);
    --bad.abi_version;
    --bad.struct_size;
    assert(registry.add(&bad) == CR_INCOMPATIBLE);
    ++bad.struct_size;
    bad.capabilities |= 2;
    assert(registry.add(&bad) == CR_UNSUPPORTED);
    bad.capabilities = 0;
    assert(registry.add(&bad) == CR_INVALID);
    bad.read = nullptr;
    bad.step = nullptr;
    assert(registry.add(&bad) == CR_INVALID);
    assert(registry.size() == 2);
}

void lifecycle() {
    CoreSession s;
    Buffers b;
    Observation info;
    std::array<uint8_t, 4> bytes{};
    assert(s.start() == CR_BAD_STATE);
    assert(s.begin(cr_example_basic(), CR_CAP_OBSERVATION) == CR_UNSUPPORTED);
    assert(s.begin(cr_example_basic()) == CR_OK);
    assert(s.state() == CoreState::loading);
    assert(s.cancel() == CR_OK);
    assert(s.load(input, "demo") == CR_BAD_STATE);
    for (unsigned i = 0; i < 1000; ++i) {
        assert(s.begin(cr_example_basic()) == CR_OK);
        assert(s.begin(cr_example()) == CR_BAD_STATE);
        assert(s.load(input, "demo") == CR_OK);
        assert(s.state() == CoreState::ready);
        assert(s.observe(0, bytes, info) == CR_UNSUPPORTED);
        assert(s.start() == CR_OK);
        assert(s.step(0, b.pixels, b.samples, b.count) == CR_OK);
        assert(s.close() == CR_OK);
        assert(s.close() == CR_OK);
        assert(s.state() == CoreState::inactive);
    }
    assert(s.begin(cr_example(), CR_CAP_OBSERVATION) == CR_OK);
    assert(s.load(input, "demo") == CR_OK);
    assert(s.cancel() == CR_BAD_STATE);
    assert(s.observe(0, bytes, info) == CR_OK && info.frame == 0);
    assert(s.start() == CR_OK);
    assert(s.step(2, b.pixels, b.samples, b.count) == CR_INVALID);
    assert(s.step(1, {}, b.samples, b.count) == CR_BUFFER);
    assert(s.step(1, b.pixels, {}, b.count) == CR_BUFFER);
    assert(s.step(1, b.pixels, b.samples, b.count) == CR_OK);
    assert(b.count == 1600 && b.pixels[0] == 0xFF2A0101u);
    assert(s.pause() == CR_OK);
    assert(s.step(0, b.pixels, b.samples, b.count) == CR_BAD_STATE && b.count == 0);
    assert(s.observe(0, bytes, info) == CR_OK);
    assert(info.system == "synthetic" && info.content_id == "demo");
    assert(info.state == CoreState::paused && info.frame == 1);
    assert(bytes[0] == 42 && bytes[1] == 1 && bytes[2] == 1 && bytes[3] == 0xA5);
    assert(s.observe(1, bytes, info) == CR_BUFFER);
    assert(s.observe(UINT32_MAX, bytes, info) == CR_BUFFER);
    assert(s.observe(0, {}, info) == CR_INVALID);
    assert(s.start() == CR_OK);
    assert(s.step(0, b.pixels, b.samples, b.count) == CR_OK);
    assert(s.observe(0, bytes, info) == CR_OK && info.frame == 2);
    assert(s.close() == CR_OK);
    assert(info.content_id == "demo");
    assert(s.observe(0, bytes, info) == CR_BAD_STATE);
}

int destroyed = 0;
void failures() {
    auto core = *cr_example();
    core.destroy = [](void* instance) {
        ++destroyed;
        cr_example()->destroy(instance);
    };
    CoreSession s;
    assert(s.begin(&core) == CR_OK);
    assert(s.load(std::array<uint8_t, 1>{0}, "bad") == CR_LOAD_FAILED);
    assert(s.state() == CoreState::error && destroyed == 1);
    assert(s.close() == CR_OK && destroyed == 1);
    core.load = [](void*, const uint8_t*, uint32_t, cr_format* out) -> int32_t {
        *out = {UINT32_MAX, 2, 60, 48000, 2, 4};
        return CR_OK;
    };
    assert(s.begin(&core) == CR_OK);
    assert(s.load(input, "bad-size") == CR_INCOMPATIBLE);
    assert(s.close() == CR_OK && destroyed == 2);
    core.load = cr_example()->load;
    core.read = [](const void*, uint32_t, uint8_t* out, uint32_t) -> uint32_t {
        *out = 10;
        return 1;
    };
    core.step = [](void*, uint32_t, cr_frame* out) -> int32_t {
        out->sample_count = out->sample_capacity + 2;
        return CR_OK;
    };
    assert(s.begin(&core) == CR_OK && s.load(input, "partial") == CR_OK);
    std::array<uint8_t, 2> bytes{1, 2};
    Observation obs;
    assert(s.observe(0, bytes, obs) == CR_BUFFER);
    assert(bytes[0] == 0 && bytes[1] == 0 && obs.content_id.empty());
    Buffers b;
    assert(s.start() == CR_OK);
    assert(s.step(0, b.pixels, b.samples, b.count) == CR_BUFFER);
    assert(s.state() == CoreState::error && destroyed == 3 && b.count == 0);
    assert(s.close() == CR_OK);
    core.create = []() -> void* { return nullptr; };
    assert(s.begin(&core) == CR_CORE_FAILED);
    assert(s.close() == CR_OK && destroyed == 3);
}

void concurrent_close() {
    static std::binary_semaphore entered(0), proceed(0);
    auto core = *cr_example();
    core.step = [](void* instance, uint32_t buttons, cr_frame* frame) {
        entered.release();
        proceed.acquire();
        return cr_example()->step(instance, buttons, frame);
    };
    CoreSession s;
    Buffers b;
    assert(s.begin(&core) == CR_OK && s.load(input, "thread") == CR_OK);
    assert(s.start() == CR_OK);
    std::thread render([&] { assert(s.step(1, b.pixels, b.samples, b.count) == CR_OK); });
    entered.acquire();
    std::binary_semaphore closing(0);
    std::thread closer([&] {
        closing.release();
        assert(s.close() == CR_OK);
    });
    closing.acquire();
    proceed.release();
    render.join();
    closer.join();
    assert(s.state() == CoreState::inactive);
    assert(s.step(0, b.pixels, b.samples, b.count) == CR_BAD_STATE);
}
} // namespace

int main() {
    android_sessions();
    registration();
    lifecycle();
    failures();
    concurrent_close();
}
