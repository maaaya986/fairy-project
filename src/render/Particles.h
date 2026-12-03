#pragma once
#include <Arduino.h>
#include "SpriteRenderer.h"

// Small fixed-size particle pool for floating hearts (no heap allocation).
class HeartParticles
{
public:
    void spawn(float x, float y)
    {
        for (auto &p : pool_)
        {
            if (!p.active)
            {
                p.active = true;
                p.x = x + (float)random(-10, 11);
                p.y = y;
                p.vx = (float)random(-8, 9);
                p.age = 0;
                return;
            }
        }
    }

    void update(uint32_t dtMs)
    {
        float dt = (float)dtMs / 1000.0f;
        for (auto &p : pool_)
        {
            if (!p.active)
                continue;
            p.age += dtMs;
            p.y -= 38.0f * dt;
            p.x += p.vx * dt;
            if (p.age > 1300)
                p.active = false;
        }
    }

    void render(Arduino_Canvas *g) const
    {
        for (const auto &p : pool_)
        {
            if (!p.active)
                continue;
            int16_t sz = 5 + (int16_t)(p.age / 260);
            SpriteRenderer::drawHeart(g, (int16_t)p.x, (int16_t)p.y, sz, p.age > 900 ? 0xFCB2 : 0xF8B2);
        }
    }

private:
    struct P
    {
        float x = 0, y = 0, vx = 0;
        uint16_t age = 0;
        bool active = false;
    };
    P pool_[10];
};
