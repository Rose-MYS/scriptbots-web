#include "World.h"
#include "WebView.h"
#include "rng.h"

#include <emscripten.h>
#include <cstdio>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>

namespace {
std::unique_ptr<World> world;
WebView display;
int selected = -1;

// Read living agents through the same ordered, read-only interface as the desktop view.
template<class Visit>
class AgentVisitor final : public View {
public:
    explicit AgentVisitor(Visit visit) : visit(visit) {}
    void drawAgent(const Agent& a) override { visit(a); }
    void drawFood(int, int, float) override {}
    void drawMisc() override {}
private:
    Visit visit;
};

template<class T>
void writeArray(std::ostream& out, const std::vector<T>& values) {
    out << '[';
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        out << values[i];
    }
    out << ']';
}
}

namespace {
void writeLife(std::ostream& out, const LifeRecord& r) {
    out << "{\"id\":" << r.id << ",\"parentid\":" << r.parentid
        << ",\"generation\":" << r.generation << ",\"birth\":" << r.birth
        << ",\"death\":" << r.death << '}';
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void sb_add_food(float x, float y, float radius) {
    if (world) world->addFoodAt(x,y,radius);
}
EMSCRIPTEN_KEEPALIVE int sb_add_agent(float x, float y, int kind) {
    return world ? world->addAgentAt(x,y,kind) : -1;
}
EMSCRIPTEN_KEEPALIVE int sb_clear_area(float x, float y, float radius) {
    return world ? world->clearArea(x,y,radius) : 0;
}
EMSCRIPTEN_KEEPALIVE int sb_force_reproduce(int id) {
    return world && world->forceReproduce(id);
}
EMSCRIPTEN_KEEPALIVE const char* sb_interventions() {
    if (!world) return "[]";
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << '[';
    bool first = true;
    for (const auto& event : world->interventions()) {
        if (!first) out << ',';
        first = false;
        out << "{\"step\":" << event.step << ",\"type\":\"" << event.type << "\",\"args\":";
        writeArray(out,event.args);
        out << '}';
    }
    out << ']';
    static std::string json;
    json = out.str();
    return json.c_str();
}
EMSCRIPTEN_KEEPALIVE const char* sb_lineage(int id) {
    LifeRecord r;
    if (!world || id < 0 || !world->lifeRecord(id,r)) return "null";
    std::ostringstream out;
    out << "{\"self\":";
    writeLife(out,r);
    out << ",\"ancestors\":[";
    for (int i = 0; i < 20 && r.parentid >= 0 && world->lifeRecord(r.parentid,r); ++i) {
        if (i) out << ',';
        writeLife(out,r);
    }
    out << "],\"children\":[";
    bool first = true;
    for (const auto& child : world->childrenOf(id)) {
        if (!first) out << ',';
        first = false;
        writeLife(out,child);
    }
    out << "]}";
    static std::string json;
    json = out.str();
    return json.c_str();
}
EMSCRIPTEN_KEEPALIVE const char* sb_stats() {
    if (!world) return "null";
    const auto counts = world->numHerbCarnivores();
    const int n = world->numAgents();
    const double divisor = n ? n : 1;
    double herb = 0, speed = 0, smell = 0, sound = 0, hearing = 0, vision = 0, blood = 0;
    double temperature = 0, activity = 0;
    int highest = 0;
    std::vector<double> outputs(OUTPUTSIZE);
    AgentVisitor accumulate([&](const Agent& a) {
        highest = std::max(highest,a.gencount);
        herb += a.herbivore;
        speed += a.lastDistance;
        smell += a.smellmod;
        sound += a.soundmod;
        hearing += a.hearmod;
        vision += a.eyesensmod;
        blood += a.bloodmod;
        temperature += a.temperature_preference;
        for (size_t i = 0; i < a.out.size(); ++i) outputs[i] += a.out[i];
    });
    world->draw(&accumulate,false);
    for (auto& value : outputs) { value /= divisor; activity += value; }
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10)
        << "{\"step\":" << world->step() << ",\"herb\":" << counts.first << ",\"carn\":" << counts.second
        << ",\"highest\":" << highest << ",\"herbivore\":" << herb/divisor << ",\"speed\":" << speed/divisor
        << ",\"smell\":" << smell/divisor << ",\"sound\":" << sound/divisor << ",\"hearing\":" << hearing/divisor
        << ",\"vision\":" << vision/divisor << ",\"blood\":" << blood/divisor
        << ",\"temperature\":" << temperature/divisor << ",\"activity\":" << activity/outputs.size() << ",\"outputs\":";
    writeArray(out,outputs);
    out << '}';
    static std::string json;
    json = out.str();
    return json.c_str();
}
EMSCRIPTEN_KEEPALIVE void sb_init(uint32_t seed) {
    rng::seed(seed);
    world = std::make_unique<World>();
    selected = -1;
}

EMSCRIPTEN_KEEPALIVE void sb_step(int n) {
    for (int i = 0; world && i < n; ++i) world->update();
}

EMSCRIPTEN_KEEPALIVE void sb_draw(int drawFood) {
    if (world) display.frame(*world, drawFood != 0, selected);
}

EMSCRIPTEN_KEEPALIVE int sb_select(float x, float y) {
    selected = -1;
    if (!world) return selected;
    float nearest = conf::BOTRADIUS * conf::BOTRADIUS;
    AgentVisitor hit([&](const Agent& a) {
        const float dx = a.pos.x - x, dy = a.pos.y - y;
        const float squared = dx * dx + dy * dy;
        if (squared <= nearest) {
            nearest = squared;
            selected = a.id;
        }
    });
    world->draw(&hit, false);
    return selected;
}

EMSCRIPTEN_KEEPALIVE const char* sb_counts() {
    if (!world) return "null";
    const auto counts = world->numHerbCarnivores();
    static char buffer[192];
    std::snprintf(buffer, sizeof buffer,
        "{\"herb\":%d,\"carn\":%d,\"epoch\":%d,\"width\":%d,\"height\":%d,\"cell\":%d,\"radius\":%g}",
        counts.first, counts.second, world->epoch(), conf::WIDTH, conf::HEIGHT, conf::CZ,
        static_cast<double>(conf::BOTRADIUS));
    return buffer;
}

EMSCRIPTEN_KEEPALIVE const char* sb_agent_info(int id) {
    if (!world || id < 0) return "null";
    const Agent* found = nullptr;
    AgentVisitor find([&](const Agent& a) { if (a.id == id) found = &a; });
    world->draw(&find, false);
    if (!found) return "null";
    const Agent& a = *found;
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<float>::max_digits10)
        << "{\"id\":" << a.id << ",\"age\":" << a.age << ",\"generation\":" << a.gencount
        << ",\"parentid\":" << a.parentid << ",\"x\":" << a.pos.x << ",\"y\":" << a.pos.y
        << ",\"health\":" << a.health << ",\"herbivore\":" << a.herbivore
        << ",\"temperature\":" << a.temperature_preference
        << ",\"smell\":" << a.smellmod << ",\"sound\":" << a.soundmod
        << ",\"hearing\":" << a.hearmod << ",\"vision\":" << a.eyesensmod
        << ",\"blood\":" << a.bloodmod << ",\"w1\":" << a.w1 << ",\"w2\":" << a.w2
        << ",\"repcounter\":" << a.repcounter << ",\"inputs\":";
    writeArray(out, a.in);
    out << ",\"outputs\":";
    writeArray(out, a.out);
    out << '}';
    static std::string json;
    json = out.str();
    return json.c_str();
}
}
