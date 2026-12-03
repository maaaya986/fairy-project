#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "../ui/UIComponents.h"
#include "../render/SpriteRenderer.h"
#include "Config.h"

// Minimal placeholder scene: title + Exit button back to the Main Room.
class StubScene : public Scene
{
public:
    StubScene(GameContext &c, const char *title, uint16_t color, const char *subtitle)
        : Scene(c), color_(color)
    {
        snprintf(title_, sizeof(title_), "%s", title);
        snprintf(subtitle_, sizeof(subtitle_), "%s", subtitle);
        exit_.setPill(222, 10, 88, 38, "Exit", Col::PINK_DARK);
    }

    void onEnter() override { lastEv_ = TouchEvent(); }

    void update(uint32_t dtMs) override { (void)dtMs; }

    void handleTouch(const TouchEvent &ev) override
    {
        lastEv_ = ev;
        if (exit_.tapped(ev))
            changeScene(SceneId::MAIN_ROOM);
    }

    void render(Arduino_Canvas *g) override
    {
        g->fillScreen(color_);
        g->fillRoundRect(30, 150, 260, 150, 24, Col::INK);
        g->fillRoundRect(33, 153, 254, 144, 22, Col::PANEL);
        SpriteRenderer::textCentered(g, title_, 160, 205, 3, Col::PINK_DARK);
        SpriteRenderer::textCentered(g, subtitle_, 160, 255, 1, Col::INK);
        exit_.render(g, lastEv_);
    }

private:
    char title_[24];
    char subtitle_[40];
    uint16_t color_;
    Button exit_;
    TouchEvent lastEv_;
};
