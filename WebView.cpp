#include "WebView.h"
#include "World.h"
#include <emscripten.h>

EM_JS(void, beginFrame, (int epoch, int count), {
    Module['sbBeginFrame'](epoch, count);
});
EM_JS(void, food, (int x, int y, float q), {
    Module['sbFood'](x, y, q);
});
EM_JS(void, agent, (int id, float x, float y, float angle, float r, float g, float b,
                    float health, float spike, float herbivore, int selected), {
    Module['sbAgent'](id, x, y, angle, r, g, b, health, spike, herbivore, selected);
});
EM_JS(void, endFrame, (), { Module['sbEndFrame'](); });

void WebView::frame(World& world, bool drawFood, int selectedId) {
    selected = selectedId;
    beginFrame(world.epoch(), world.numAgents());
    world.draw(this, drawFood);
}

void WebView::drawAgent(const Agent& a) {
    agent(a.id, a.pos.x, a.pos.y, a.angle, a.red, a.gre, a.blu,
          a.health, a.spikeLength, a.herbivore, a.id == selected);
}

void WebView::drawFood(int x, int y, float quantity) { food(x, y, quantity); }
void WebView::drawMisc() { endFrame(); }
