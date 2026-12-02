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

void writeArray(std::ostream& out, const std::vector<float>& values) {
    out << '[';
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        out << values[i];
    }
    out << ']';
}
}

extern "C" {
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
