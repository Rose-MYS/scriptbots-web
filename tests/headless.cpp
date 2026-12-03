#include "World.h"
#include "rng.h"

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cinttypes>
#include <fstream>
#include <sstream>
#include <cmath>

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

// Rolling hash of each rendered frame in simulation order, including nonempty food cells.
class FrameTrace : public View {
public:
    uint32_t hash = 2166136261u;
    void drawFood(int x, int y, float q) override {
        if (q != 0) { word(x); word(y); number(q); }
    }
    void drawAgent(const Agent& a) override {
        word(a.id);
        for (float v : {a.pos.x,a.pos.y,a.angle,a.health,a.spikeLength,a.herbivore}) number(v);
    }
    void drawMisc() override {}
private:
    void word(uint32_t bits) { hash = (hash ^ bits) * 16777619u; }
    void number(float value) {
        uint32_t bits;
        std::memcpy(&bits,&value,sizeof(bits));
        word(bits);
    }
};

struct Command {
    unsigned step;
    std::string type;
    float x = 0, y = 0, radius = 0;
    int value = 0;
    void apply(World& world) const {
        if (type == "add_food") world.addFoodAt(x,y,radius);
        else if (type == "add_agent") world.addAgentAt(x,y,value);
        else if (type == "clear_area") world.clearArea(x,y,radius);
        else world.forceReproduce(value);
    }
};

bool loadScript(const char* path, unsigned steps, std::vector<Command>& commands) {
    std::ifstream file(path);
    if (!file) { std::fprintf(stderr, "Cannot open %s\n", path); return false; }
    std::string line;
    unsigned lineNumber = 0;
    while (std::getline(file,line)) {
        ++lineNumber;
        std::istringstream row(line.substr(0,line.find('#')));
        row >> std::ws;
        if (row.eof()) continue;
        Command c{};
        bool valid = bool(row >> c.step >> c.type) && c.step <= steps
            && (commands.empty() || c.step >= commands.back().step);
        if (c.type == "force_reproduce") valid = valid && bool(row >> c.value);
        else {
            valid = valid && bool(row >> c.x >> c.y) && c.x >= 0 && c.x < conf::WIDTH
                && c.y >= 0 && c.y < conf::HEIGHT;
            if (c.type == "add_agent")
                valid = valid && bool(row >> c.value) && (c.value == 0 || c.value == 1);
            else
                valid = valid && (c.type == "clear_area" || c.type == "add_food")
                    && bool(row >> c.radius) && c.radius >= 0 && std::isfinite(c.radius);
        }
        std::string extra;
        if (!valid || row >> extra) {
            std::fprintf(stderr, "Invalid command at %s:%u\n", path,lineNumber);
            return false;
        }
        commands.push_back(c);
    }
    return !file.bad();
}

bool parseNumber(const char* arg, std::uint32_t& value) {
    const char* end = arg + std::strlen(arg);
    const auto result = std::from_chars(arg, end, value);
    return result.ec == std::errc{} && result.ptr == end;
}
}

int main(int argc, char** argv) {
    std::uint32_t seed, steps, every;
    if ((argc != 4 && argc != 5) || !parseNumber(argv[1], seed) || !parseNumber(argv[2], steps)
        || !parseNumber(argv[3], every) || every == 0) {
        std::fprintf(stderr, "Usage: headless <seed> <steps> <every> [intervention-script] (unsigned integers, every > 0)\n");
        return 2;
    }

    std::vector<Command> commands;
    if (argc == 5 && !loadScript(argv[4],steps,commands)) return 2;
    size_t next = 0;
    rng::seed(seed);
    World world;
    auto intervene = [&](unsigned step) {
        while (next < commands.size() && commands[next].step == step) commands[next++].apply(world);
    };
    FrameTrace trace;
    intervene(0);
    for (std::uint32_t i = 0; i < steps; ++i) {
        world.update();
        const auto step = i + 1;
        intervene(step);
        if (argc == 5) world.draw(&trace,true);
        if (step % every == 0) {
            Summary summary;
            world.draw(&summary, false);
            const auto counts = world.numHerbCarnivores();
            std::printf("step=%" PRIu32 " epoch=%d agents=%d herb=%d carn=%d x=%.6f y=%.6f health=%.6f",
                        step, world.epoch(), world.numAgents(), counts.first, counts.second,
                        summary.x, summary.y, summary.health);
            if (argc == 5) std::printf(" trace=%08" PRIx32, trace.hash);
            std::putchar('\n');
        }
    }
    Summary finalState;
    world.draw(&finalState, false);
    std::printf("checksum=%016" PRIx64 "\n", finalState.checksum);
}
