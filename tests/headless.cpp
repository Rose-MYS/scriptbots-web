#include "World.h"
#include "rng.h"

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cinttypes>

namespace {
// World already visits every living agent in order through this interface.
class Summary : public View {
public:
    double x = 0, y = 0, health = 0;
    std::uint64_t checksum = 14695981039346656037ULL;

    void drawAgent(const Agent& a) override {
        x += a.pos.x;
        y += a.pos.y;
        health += a.health;
        addWord(a.id);
        addWord(a.age);
        addWord(a.gencount);
        for (float value : {a.pos.x, a.pos.y, a.health, a.angle, a.herbivore,
                            a.spikeLength, a.w1, a.w2, a.repcounter}) {
            std::uint32_t bits;
            static_assert(sizeof(bits) == sizeof(value));
            std::memcpy(&bits, &value, sizeof(bits));
            addWord(bits);
        }
    }
    void drawFood(int, int, float) override {}
    void drawMisc() override {}

private:
    // FNV-1a, least significant byte first, independent of struct padding.
    void addWord(std::uint32_t word) {
        for (int i = 0; i < 4; ++i) {
            checksum ^= word & 0xffu;
            checksum *= 1099511628211ULL;
            word >>= 8;
        }
    }
};

bool parseNumber(const char* arg, std::uint32_t& value) {
    const char* end = arg + std::strlen(arg);
    const auto result = std::from_chars(arg, end, value);
    return result.ec == std::errc{} && result.ptr == end;
}
}

int main(int argc, char** argv) {
    std::uint32_t seed, steps, every;
    if (argc != 4 || !parseNumber(argv[1], seed) || !parseNumber(argv[2], steps)
        || !parseNumber(argv[3], every) || every == 0) {
        std::fprintf(stderr, "Usage: headless <seed> <steps> <every> (unsigned integers, every > 0)\n");
        return 2;
    }

    rng::seed(seed);
    World world;
    for (std::uint32_t i = 0; i < steps; ++i) {
        world.update();
        const auto step = i + 1;
        if (step % every == 0) {
            Summary summary;
            world.draw(&summary, false);
            const auto counts = world.numHerbCarnivores();
            std::printf("step=%" PRIu32 " epoch=%d agents=%d herb=%d carn=%d x=%.6f y=%.6f health=%.6f\n",
                        step, world.epoch(), world.numAgents(), counts.first, counts.second,
                        summary.x, summary.y, summary.health);
        }
    }
    Summary finalState;
    world.draw(&finalState, false);
    std::printf("checksum=%016" PRIx64 "\n", finalState.checksum);
}
