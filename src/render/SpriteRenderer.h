#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "../entities/Fairy.h"

enum class Icon : uint8_t { NONE, SHOP, FOREST, PETS, PLAY, MOON, COIN, CLOSE };

// Everything the renderer needs to draw the fairy (keeps logic decoupled).
struct FairyView
{
    int16_t x = 0, y = 0;
    FairyState state = FairyState::ROAMING;
    Mood mood = Mood::HAPPY;
    bool faceRight = true;
    bool hungry = false;
    uint32_t ms = 0;
    const char *label = nullptr;
};

// All placeholder art is generated from simple geometry. Swap these bodies for
// real sprite blits later without touching scenes or game logic.
namespace SpriteRenderer {
void text(Arduino_Canvas *g, const char *s, int16_t x, int16_t y, uint8_t size, uint16_t color);
void textCentered(Arduino_Canvas *g, const char *s, int16_t cx, int16_t cy, uint8_t size, uint16_t color);
void textOutlined(Arduino_Canvas *g, const char *s, int16_t cx, int16_t cy, uint8_t size); // white + dark outline, no backing box
void textRight(Arduino_Canvas *g, const char *s, int16_t rx, int16_t y, uint8_t size, uint16_t color);

void drawRoom(Arduino_Canvas *g, bool night);
void drawFairy(Arduino_Canvas *g, const FairyView &v);
void drawPetCompanion(Arduino_Canvas *g, int16_t x, int16_t y, uint32_t ms);
void drawPoop(Arduino_Canvas *g, int16_t x, int16_t y);
void drawHeart(Arduino_Canvas *g, int16_t x, int16_t y, int16_t size, uint16_t color);
void drawZzz(Arduino_Canvas *g, int16_t x, int16_t y, uint32_t ms);
void drawFace(Arduino_Canvas *g, int16_t cx, int16_t cy, int16_t r, Mood mood);
void drawIcon(Arduino_Canvas *g, Icon icon, int16_t cx, int16_t cy, int16_t r, uint16_t color);
void drawCoin(Arduino_Canvas *g, int16_t cx, int16_t cy, int16_t r);
void drawHungerBar(Arduino_Canvas *g, int16_t x, int16_t y, int16_t w, int16_t h, float pct, bool wellFed);
void drawFoodIcon(Arduino_Canvas *g, uint8_t itemId, int16_t cx, int16_t cy);
void dimScreen(Arduino_Canvas *g); // darken framebuffer (modal backdrop)
} // namespace SpriteRenderer
