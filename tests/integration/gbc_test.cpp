// SPDX-License-Identifier: AGPL-3.0-only
#include "ravencore_gbc.h"
#include "session/core_session.h"
#include <example.h>

#include <cassert>
#include <cstdio>
#include <vector>

int main() {
    raven::Registry registry;
    assert(registry.add(rr_example()) == RR_OK);
    assert(registry.add(raven_gbc()) == RR_OK);
    assert(registry.size() == 2);
    raven::CoreSession session;
    assert(session.begin(registry.find("ravencore-gbc"), RR_CAP_OBSERVATION) == RR_OK);
    const auto rom = gbc_fixture();
    assert(session.load(rom, "synthetic-gbc-v1") == RR_OK);
    const auto format = session.format();
    assert(format.width == 160 && format.height == 144);
    std::vector<uint32_t> video(format.width * format.height);
    std::vector<int16_t> audio(format.max_samples);
    raven::Observation info;
    uint8_t memory[2]{};
    assert(session.start() == RR_OK);
    uint32_t count = 0;
    uint64_t total = 0;
    for (unsigned i = 0; i < 60; ++i) {
        const bool pressed = (i % 2) != 0;
        assert(session.step(pressed ? 1u << 4 : 0, video, audio, count) == RR_OK);
        total += count;
        assert(session.observe(0xC123, memory, info) == RR_OK);
        assert(info.frame == i + 1 && memory[0] == 0x5A);
        assert(memory[1] == (pressed ? 0 : 1));
        assert(info.system == "gbc" && info.content_id == "synthetic-gbc-v1");
    }
    assert(total > 0 && (video[0] >> 24) == 255);
    assert(session.pause() == RR_OK);
    assert(session.step(0, video, audio, count) == RR_BAD_STATE);
    assert(session.observe(0xC123, memory, info) == RR_OK && info.frame == 60);
    assert(session.start() == RR_OK && session.step(0, video, audio, count) == RR_OK);
    assert(session.close() == RR_OK);
    std::printf("GBC 60 frames %ux%u %.4f fps, %u Hz, %llu samples, WRAM[0xC123]=0x%02X\n",
                format.width, format.height, format.fps, format.audio_hz,
                static_cast<unsigned long long>(total), static_cast<unsigned>(memory[0]));
}
