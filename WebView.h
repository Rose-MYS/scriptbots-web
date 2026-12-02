#pragma once

#include "View.h"

class World;

class WebView final : public View {
public:
    void frame(World& world, bool drawFood, int selectedId);
    void drawAgent(const Agent& agent) override;
    void drawFood(int x, int y, float quantity) override;
    void drawMisc() override;

private:
    int selected = -1;
};
