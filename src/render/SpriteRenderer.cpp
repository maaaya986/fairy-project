#include "SpriteRenderer.h"
#include <math.h>
#include <string.h>
#include "Config.h"
#include "../data/ItemRegistry.h"

namespace SpriteRenderer {

static constexpr float DEG = 0.0174533f;

// Thick arc made of dots (angles in degrees, 0 = right, 90 = down).
static void arc(Arduino_Canvas *g, int16_t cx, int16_t cy, int16_t r, int a0, int a1, int16_t thick, uint16_t c)
{
    for (int a = a0; a <= a1; a += 12)
    {
        int16_t px = cx + (int16_t)(cosf(a * DEG) * r);
        int16_t py = cy + (int16_t)(sinf(a * DEG) * r);
        g->fillCircle(px, py, thick, c);
    }
}

// ---------------------------------------------------------------------------
// Text
// ---------------------------------------------------------------------------
void text(Arduino_Canvas *g, const char *s, int16_t x, int16_t y, uint8_t size, uint16_t color)
{
    g->setTextWrap(false);
    g->setTextSize(size);
    g->setTextColor(color);
    g->setCursor(x, y);
    g->print(s);
}

void textCentered(Arduino_Canvas *g, const char *s, int16_t cx, int16_t cy, uint8_t size, uint16_t color)
{
    int16_t w = (int16_t)(strlen(s) * 6 * size);
    text(g, s, cx - w / 2, cy - (4 * size), size, color);
}

void textOutlined(Arduino_Canvas *g, const char *s, int16_t cx, int16_t cy, uint8_t size)
{
    static const int8_t off[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (auto &o : off)
        textCentered(g, s, cx + o[0], cy + o[1], size, Col::INK);
    textCentered(g, s, cx, cy, size, Col::WHITE);
}

void textRight(Arduino_Canvas *g, const char *s, int16_t rx, int16_t y, uint8_t size, uint16_t color)
{
    int16_t w = (int16_t)(strlen(s) * 6 * size);
    text(g, s, rx - w, y, size, color);
}

// ---------------------------------------------------------------------------
// Room
// ---------------------------------------------------------------------------
void drawRoom(Arduino_Canvas *g, bool night)
{
    uint16_t wall = night ? Col::WALL_NIGHT : Col::WALL;
    uint16_t stripe = night ? Col::WALL_STRIPE_NIGHT : Col::WALL_STRIPE;
    uint16_t floor = night ? Col::FLOOR_NIGHT : Col::FLOOR;
    uint16_t floorLine = night ? Col::FLOOR_LINE_NIGHT : Col::FLOOR_LINE;
    uint16_t sky = night ? Col::SKY_NIGHT : Col::SKY;

    g->fillRect(0, 0, Cfg::SCREEN_W, 300, wall);
    for (int16_t x = 0; x < Cfg::SCREEN_W; x += 32)
        g->fillRect(x, 0, 16, 300, stripe);
    g->fillRect(0, 300, Cfg::SCREEN_W, Cfg::SCREEN_H - 300, floor);
    for (int16_t y = 330; y < Cfg::SCREEN_H; y += 30)
        g->drawFastHLine(0, y, Cfg::SCREEN_W, floorLine);
    for (int16_t y = 300, row = 0; y < Cfg::SCREEN_H; y += 30, row++)
        for (int16_t x = (row & 1) ? 40 : 0; x < Cfg::SCREEN_W; x += 80)
            g->drawFastVLine(x, y, 30, floorLine);
    g->fillRect(0, 296, Cfg::SCREEN_W, 8, Col::WOOD);

    // Arched window
    g->fillCircle(160, 118, 40, Col::WOOD);
    g->fillRect(120, 118, 80, 70, Col::WOOD);
    g->fillCircle(160, 118, 34, sky);
    g->fillRect(126, 118, 68, 64, sky);
    g->drawFastVLine(160, 84, 98, Col::WOOD);
    g->drawFastHLine(126, 132, 68, Col::WOOD);
    g->fillRoundRect(112, 186, 96, 9, 3, Col::WOOD);
    if (night)
    {
        g->fillCircle(178, 108, 9, Col::YELLOW);
        g->fillCircle(182, 105, 8, sky);
        g->fillCircle(140, 100, 1, Col::WHITE);
        g->fillCircle(150, 150, 1, Col::WHITE);
        g->fillCircle(184, 154, 1, Col::WHITE);
    }
    else
    {
        g->fillCircle(178, 104, 9, Col::YELLOW);
        g->fillEllipse(146, 150, 16, 6, Col::WHITE);
        g->fillEllipse(156, 146, 10, 6, Col::WHITE);
    }

    // Picture frame
    g->fillRoundRect(74, 96, 34, 42, 4, Col::WOOD);
    g->fillRoundRect(78, 100, 26, 34, 2, night ? Col::WALL_STRIPE_NIGHT : Col::MINT);
    g->fillCircle(91, 114, 5, Col::PINK);
    g->fillTriangle(80, 132, 102, 132, 91, 120, Col::GREEN);

    // Left shelf with books
    g->fillRoundRect(70, 240, 66, 6, 2, Col::WOOD);
    static const uint16_t bookCols[5] = {Col::PINK_DARK, Col::LAVENDER, Col::YELLOW, Col::MINT, Col::RED};
    for (int i = 0; i < 5; i++)
        g->fillRect(74 + i * 11, 240 - 20 - (i % 2) * 4, 9, 20 + (i % 2) * 4, bookCols[i]);

    // Right shelf with plant
    g->fillRoundRect(190, 222, 62, 6, 2, Col::WOOD);
    g->fillRoundRect(228, 208, 16, 14, 3, Col::PINK_DARK);
    g->fillCircle(236, 202, 7, Col::GREEN);
    g->fillCircle(229, 206, 5, Col::GREEN_DARK);
    g->fillCircle(244, 206, 5, Col::GREEN_DARK);
    g->fillRoundRect(196, 206, 12, 16, 3, Col::LAVENDER);
    g->fillRoundRect(212, 210, 10, 12, 3, Col::YELLOW);

    // Rug
    g->fillEllipse(Cfg::RUG_CX, Cfg::RUG_CY, 82, 34, Col::RUG);
    g->fillEllipse(Cfg::RUG_CX, Cfg::RUG_CY, 66, 26, Col::RUG_INNER);
    g->fillEllipse(Cfg::RUG_CX, Cfg::RUG_CY, 46, 16, Col::RUG);
}

// ---------------------------------------------------------------------------
// Small effects
// ---------------------------------------------------------------------------
void drawHeart(Arduino_Canvas *g, int16_t x, int16_t y, int16_t s, uint16_t c)
{
    int16_t r = s / 2 + 1;
    g->fillCircle(x - r + 1, y, r, c);
    g->fillCircle(x + r - 1, y, r, c);
    g->fillTriangle(x - s - 1, y + 1, x + s + 1, y + 1, x, y + s + r, c);
}

void drawPoop(Arduino_Canvas *g, int16_t x, int16_t y)
{
    g->fillEllipse(x, y + 8, 12, 5, Col::POOP_BROWN);
    g->fillEllipse(x, y + 2, 9, 5, Col::POOP_BROWN);
    g->fillEllipse(x, y - 4, 6, 4, Col::POOP_BROWN);
    g->fillCircle(x, y - 9, 2, Col::POOP_BROWN);
    g->fillCircle(x - 3, y + 1, 1, Col::WHITE);
    g->fillCircle(x + 3, y + 1, 1, Col::WHITE);
    g->fillCircle(x - 3, y + 1, 0, Col::INK);
    g->fillCircle(x + 3, y + 1, 0, Col::INK);
    // stink lines
    g->drawLine(x - 12, y - 8, x - 8, y - 16, Col::GREEN_DARK);
    g->drawLine(x + 12, y - 8, x + 8, y - 16, Col::GREEN_DARK);
}

void drawZzz(Arduino_Canvas *g, int16_t x, int16_t y, uint32_t ms)
{
    for (int i = 0; i < 3; i++)
    {
        uint32_t phase = (ms / 5 + i * 330) % 1000;
        int16_t zx = x + i * 9 + (int16_t)(phase / 60);
        int16_t zy = y - (int16_t)(phase / 22);
        uint8_t sz = 1 + (uint8_t)(i);
        text(g, "z", zx, zy, sz, Col::WHITE);
    }
}

void drawCoin(Arduino_Canvas *g, int16_t cx, int16_t cy, int16_t r)
{
    g->fillCircle(cx, cy, r, Col::GOLD);
    g->fillCircle(cx, cy, r - 3, Col::YELLOW);
    g->fillRect(cx - 1, cy - r / 2, 3, r, Col::GOLD);
}

void drawFace(Arduino_Canvas *g, int16_t cx, int16_t cy, int16_t r, Mood mood)
{
    uint16_t c = mood == Mood::HAPPY ? Col::YELLOW : (mood == Mood::NEUTRAL ? rgb565(255, 200, 150) : rgb565(170, 200, 255));
    g->fillCircle(cx, cy, r, Col::INK);
    g->fillCircle(cx, cy, r - 2, c);
    int16_t e = r / 3;
    g->fillCircle(cx - e, cy - e + 1, 2, Col::INK);
    g->fillCircle(cx + e, cy - e + 1, 2, Col::INK);
    if (mood == Mood::HAPPY)
        arc(g, cx, cy + 1, r / 2, 25, 155, 1, Col::INK);
    else if (mood == Mood::NEUTRAL)
        g->fillRect(cx - r / 3, cy + r / 3, 2 * (r / 3) + 1, 2, Col::INK);
    else
    {
        arc(g, cx, cy + r / 2 + 3, r / 3 + 2, 205, 335, 1, Col::INK);
        g->fillCircle(cx + e + 2, cy + 2, 2, Col::SKY);
    }
}

void drawHungerBar(Arduino_Canvas *g, int16_t x, int16_t y, int16_t w, int16_t h, float pct, bool wellFed)
{
    g->fillRoundRect(x - 2, y - 2, w + 4, h + 4, 12, wellFed ? Col::GOLD : Col::INK);
    g->fillRoundRect(x, y, w, h, 10, Col::PANEL);
    if (pct < 0)
        pct = 0;
    if (pct > 100)
        pct = 100;
    int16_t fh = (int16_t)((float)(h - 6) * pct / 100.0f);
    if (fh > 0)
    {
        uint16_t c = pct < 25 ? Col::RED : (pct < 50 ? Col::YELLOW : Col::GREEN);
        int16_t rad = fh < 8 ? fh / 2 : 7;
        g->fillRoundRect(x + 3, y + h - 3 - fh, w - 6, fh, rad, c);
    }
    for (int i = 1; i < 4; i++)
        g->drawFastHLine(x + 3, y + (h * i) / 4, 6, Col::GREY);
}

void drawFoodIcon(Arduino_Canvas *g, uint8_t id, int16_t cx, int16_t cy)
{
    bool golden = (id >= ITEM_GOLD_BERRY && id <= ITEM_GOLD_PEACH);
    switch (id)
    {
    case ITEM_BERRY:
    case ITEM_GOLD_BERRY:
        g->fillCircle(cx - 4, cy + 2, 6, golden ? Col::GOLD : rgb565(150, 60, 190));
        g->fillCircle(cx + 4, cy + 2, 6, golden ? Col::GOLD : rgb565(150, 60, 190));
        g->fillCircle(cx, cy - 3, 6, golden ? Col::YELLOW : rgb565(180, 80, 210));
        g->fillTriangle(cx - 3, cy - 10, cx + 4, cy - 10, cx, cy - 6, Col::GREEN);
        break;
    case ITEM_APPLE:
    case ITEM_GOLD_APPLE:
        g->fillCircle(cx - 4, cy + 1, 8, golden ? Col::GOLD : Col::RED);
        g->fillCircle(cx + 4, cy + 1, 8, golden ? Col::GOLD : Col::RED);
        g->drawLine(cx, cy - 7, cx + 2, cy - 12, Col::WOOD);
        g->fillCircle(cx + 5, cy - 10, 3, Col::GREEN);
        break;
    case ITEM_PEACH:
    case ITEM_GOLD_PEACH:
        g->fillCircle(cx, cy + 1, 10, golden ? Col::GOLD : rgb565(255, 170, 130));
        g->fillCircle(cx + 3, cy - 1, 6, golden ? Col::YELLOW : rgb565(255, 200, 170));
        g->drawLine(cx, cy - 9, cx, cy + 9, golden ? Col::GOLD : Col::PINK_DARK);
        g->fillCircle(cx + 5, cy - 10, 3, Col::GREEN);
        break;
    default:
    {
        int16_t sz = id == ITEM_FISH_BIG ? 12 : (id == ITEM_FISH_MEDIUM ? 10 : 8);
        uint16_t c = id == ITEM_FISH_BIG ? rgb565(80, 150, 240) : (id == ITEM_FISH_MEDIUM ? rgb565(110, 190, 230) : rgb565(160, 220, 240));
        g->fillEllipse(cx - 2, cy, sz, sz / 2 + 2, c);
        g->fillTriangle(cx + sz - 3, cy, cx + sz + 7, cy - 6, cx + sz + 7, cy + 6, c);
        g->fillCircle(cx - sz / 2, cy - 1, 2, Col::WHITE);
        g->fillCircle(cx - sz / 2, cy - 1, 1, Col::INK);
        break;
    }
    }
    if (golden)
    {
        g->drawLine(cx + 10, cy - 12, cx + 10, cy - 6, Col::WHITE);
        g->drawLine(cx + 7, cy - 9, cx + 13, cy - 9, Col::WHITE);
    }
}

void drawIcon(Arduino_Canvas *g, Icon icon, int16_t cx, int16_t cy, int16_t r, uint16_t c)
{
    int16_t s = (r * 11) / 20; // icon half-size inside a circle button
    switch (icon)
    {
    case Icon::SHOP:
        g->fillRoundRect(cx - s, cy - s / 2 + 2, 2 * s, s + s / 2 + 2, 3, c);
        g->drawCircle(cx, cy - s / 2 + 1, s / 2 + 1, c);
        g->drawCircle(cx, cy - s / 2 + 1, s / 2, c);
        break;
    case Icon::FOREST:
        g->fillTriangle(cx - s, cy + s / 3, cx + s, cy + s / 3, cx, cy - s - 2, c);
        g->fillTriangle(cx - s + 3, cy - s / 3, cx + s - 3, cy - s / 3, cx, cy - s - 8, c);
        g->fillRect(cx - 2, cy + s / 3, 5, s / 2 + 2, c);
        break;
    case Icon::PETS:
        g->fillCircle(cx, cy + s / 3 + 2, s / 2 + 3, c);
        g->fillCircle(cx - s + 1, cy - 1, s / 4 + 2, c);
        g->fillCircle(cx - s / 3, cy - s / 2 - 2, s / 4 + 2, c);
        g->fillCircle(cx + s / 3, cy - s / 2 - 2, s / 4 + 2, c);
        g->fillCircle(cx + s - 1, cy - 1, s / 4 + 2, c);
        break;
    case Icon::PLAY:
        g->fillTriangle(cx - s / 2, cy - s, cx - s / 2, cy + s, cx + s, cy, c);
        break;
    case Icon::MOON:
        g->fillCircle(cx, cy, s, c);
        g->fillCircle(cx - s / 3, cy - s / 4, s / 4, rgb565(220, 190, 80));
        g->fillCircle(cx + s / 3, cy + s / 3, s / 5, rgb565(220, 190, 80));
        break;
    case Icon::COIN:
        drawCoin(g, cx, cy, r);
        break;
    case Icon::CLOSE:
        for (int o = -1; o <= 1; o++)
        {
            g->drawLine(cx - s + o, cy - s, cx + s + o, cy + s, c);
            g->drawLine(cx - s + o, cy + s, cx + s + o, cy - s, c);
        }
        break;
    case Icon::NONE:
        break;
    }
}

void dimScreen(Arduino_Canvas *g)
{
    uint16_t *fb = g->getFramebuffer();
    if (!fb)
        return;
    const uint32_t n = (uint32_t)Cfg::SCREEN_W * Cfg::SCREEN_H;
    for (uint32_t i = 0; i < n; i++)
        fb[i] = (uint16_t)((fb[i] >> 1) & 0x7BEF);
}

// ---------------------------------------------------------------------------
// Pet companion placeholder (real pets arrive in a later slice)
// ---------------------------------------------------------------------------
void drawPetCompanion(Arduino_Canvas *g, int16_t x, int16_t y, uint32_t ms)
{
    int16_t hop = (int16_t)(fabsf(sinf((float)ms / 220.0f)) * 4);
    g->fillEllipse(x, y + 12, 11, 3, Col::SHADOW);
    g->fillEllipse(x, y - hop, 12, 10, Col::WHITE);
    g->fillTriangle(x - 10, y - 6 - hop, x - 4, y - 8 - hop, x - 9, y - 18 - hop, Col::WHITE);
    g->fillTriangle(x + 10, y - 6 - hop, x + 4, y - 8 - hop, x + 9, y - 18 - hop, Col::WHITE);
    g->fillCircle(x - 4, y - 2 - hop, 2, Col::INK);
    g->fillCircle(x + 4, y - 2 - hop, 2, Col::INK);
    g->fillCircle(x, y + 2 - hop, 1, Col::PINK_DARK);
}

// ---------------------------------------------------------------------------
// Fairy
// ---------------------------------------------------------------------------
static void drawEyesAndMouth(Arduino_Canvas *g, const FairyView &v, int16_t x, int16_t ey)
{
    int16_t exl = x - 6, exr = x + 6;
    bool blissful = v.state == FairyState::BEING_PET || v.state == FairyState::DANCING ||
                    v.state == FairyState::EATING;
    if (v.state == FairyState::SLEEPING)
    {
        arc(g, exl, ey - 1, 3, 20, 160, 1, Col::INK);
        arc(g, exr, ey - 1, 3, 20, 160, 1, Col::INK);
        g->fillCircle(x, ey + 8, 1, Col::INK);
    }
    else if (blissful)
    {
        arc(g, exl, ey + 2, 3, 200, 340, 1, Col::INK);
        arc(g, exr, ey + 2, 3, 200, 340, 1, Col::INK);
        if (v.state == FairyState::EATING)
        {
            int16_t m = (v.ms / 150) & 1 ? 3 : 2;
            g->fillCircle(x, ey + 8, m, Col::PINK_DARK);
        }
        else
            arc(g, x, ey + 5, 4, 25, 155, 1, Col::PINK_DARK);
    }
    else if (v.state == FairyState::POOPING)
    {
        g->drawLine(exl - 3, ey - 3, exl + 2, ey, Col::INK);
        g->drawLine(exl - 3, ey + 3, exl + 2, ey, Col::INK);
        g->drawLine(exr + 3, ey - 3, exr - 2, ey, Col::INK);
        g->drawLine(exr + 3, ey + 3, exr - 2, ey, Col::INK);
        g->fillRect(x - 3, ey + 8, 7, 2, Col::INK);
    }
    else if (v.state == FairyState::POUTING)
    {
        g->fillCircle(exl, ey, 2, Col::INK);
        g->fillCircle(exr, ey, 2, Col::INK);
        g->drawLine(exl - 4, ey - 6, exl + 3, ey - 3, Col::INK);
        g->drawLine(exr + 4, ey - 6, exr - 3, ey - 3, Col::INK);
        arc(g, x, ey + 13, 4, 205, 335, 1, Col::INK);
    }
    else
    {
        g->fillCircle(exl, ey, 3, Col::INK);
        g->fillCircle(exr, ey, 3, Col::INK);
        g->fillCircle(exl + 1, ey - 1, 1, Col::WHITE);
        g->fillCircle(exr + 1, ey - 1, 1, Col::WHITE);
        if (v.mood == Mood::HAPPY)
            arc(g, x, ey + 4, 4, 25, 155, 1, Col::PINK_DARK);
        else if (v.mood == Mood::NEUTRAL)
            g->fillRect(x - 3, ey + 8, 7, 2, Col::PINK_DARK);
        else
        {
            arc(g, x, ey + 12, 4, 205, 335, 1, Col::PINK_DARK);
            g->fillCircle(exr + 2, ey + 6, 2, Col::SKY);
        }
    }
}

static void drawHead(Arduino_Canvas *g, const FairyView &v, int16_t x, int16_t y, uint16_t skin)
{
    g->fillCircle(x, y, 18, Col::HAIR);
    g->fillCircle(x, y + 1, 15, skin);
    g->fillCircle(x - 8, y - 9, 8, Col::HAIR);
    g->fillCircle(x + 8, y - 9, 8, Col::HAIR);
    g->fillCircle(x, y - 12, 7, Col::HAIR);
    // little horns
    g->fillTriangle(x - 13, y - 14, x - 6, y - 17, x - 14, y - 27, Col::PINK_DARK);
    g->fillTriangle(x + 13, y - 14, x + 6, y - 17, x + 14, y - 27, Col::PINK_DARK);
    // blush
    g->fillCircle(x - 10, y + 6, 3, 0xFCB2);
    g->fillCircle(x + 10, y + 6, 3, 0xFCB2);
    drawEyesAndMouth(g, v, x, y + 1);
}

static void sparkle(Arduino_Canvas *g, int16_t x, int16_t y, int16_t r, uint16_t c)
{
    g->drawLine(x - r, y, x + r, y, c);
    g->drawLine(x, y - r, x, y + r, c);
}

void drawFairy(Arduino_Canvas *g, const FairyView &v)
{
    float t = (float)v.ms;
    int16_t x = v.x;
    int16_t y = v.y;
    bool sleeping = v.state == FairyState::SLEEPING;
    bool sick = v.state == FairyState::SICK;

    g->fillEllipse(x, y + 40, 20, 5, Col::SHADOW);

    if (sleeping)
    {
        // Curled up under a blanket
        g->fillRoundRect(x - 6, y + 2, 44, 34, 12, Col::LAVENDER);
        g->fillRoundRect(x - 6, y + 14, 44, 6, 3, Col::RUG_INNER);
        drawHead(g, v, x - 14, y + 6, Col::SKIN);
        drawZzz(g, x + 8, y - 20, v.ms);
    }
    else if (sick)
    {
        g->fillRoundRect(x - 22, y + 2, 44, 40, 16, Col::MINT);
        g->fillRoundRect(x - 22, y + 18, 44, 6, 3, Col::GREEN);
        drawHead(g, v, x, y - 8, Col::SKIN_SICK);
        // thermometer
        g->drawLine(x + 2, y + 1, x + 22, y - 3, Col::WHITE);
        g->fillCircle(x + 23, y - 3, 2, Col::RED);
        // tissue + sniffles
        g->fillRoundRect(x + 14, y + 12, 12, 10, 3, Col::WHITE);
        if ((v.ms / 600) & 1)
            g->fillCircle(x - 18, y - 18, 2, Col::SKY);
    }
    else
    {
        int16_t bob = (int16_t)(sinf(t / 280.0f) * 3.0f);
        if (v.state == FairyState::DANCING)
        {
            x += (int16_t)(sinf(t / 180.0f) * 9.0f);
            bob = -(int16_t)(fabsf(sinf(t / 160.0f)) * 7.0f);
        }
        float flap = sinf(t / 90.0f) * 5.0f;
        g->fillEllipse(x - 23, y - 2 + bob, 8 + (int16_t)(flap / 2), 16, Col::WING);
        g->fillEllipse(x + 23, y - 2 + bob, 8 + (int16_t)(flap / 2), 16, Col::WING);

        // legs, dress, arms
        g->fillRoundRect(x - 8, y + 28 + bob, 5, 9, 2, Col::SKIN);
        g->fillRoundRect(x + 4, y + 28 + bob, 5, 9, 2, Col::SKIN);
        g->fillTriangle(x - 17, y + 31 + bob, x + 17, y + 31 + bob, x, y - 2 + bob, Col::DRESS);
        g->fillRect(x - 6, y + 14 + bob, 13, 3, Col::PINK_DARK);
        int16_t armUp = (v.state == FairyState::DANCING) ? -10 : 0;
        g->fillCircle(x - 15, y + 10 + bob + armUp, 4, Col::SKIN);
        g->fillCircle(x + 15, y + 10 + bob + armUp, 4, Col::SKIN);

        drawHead(g, v, x, y - 14 + bob, Col::SKIN);

        if (v.state == FairyState::TALKING_ON_PHONE)
        {
            int16_t sx = v.faceRight ? 1 : -1;
            g->fillRoundRect(x + sx * 17 - 3, y - 16 + bob, 7, 13, 2, Col::INK);
            g->fillRoundRect(x - 22, y - 62, 44, 20, 9, Col::WHITE);
            g->fillTriangle(x - 4, y - 42, x + 6, y - 42, x, y - 36, Col::WHITE);
            for (int i = 0; i < 3; i++)
                g->fillCircle(x - 10 + i * 10, y - 52, ((v.ms / 300) % 3) == i ? 3 : 2, Col::INK);
        }
        else if (v.state == FairyState::DANCING)
        {
            int16_t nx = x + 28, ny = y - 40 - (int16_t)((v.ms / 40) % 14);
            g->fillCircle(nx, ny + 8, 3, Col::PINK_DARK);
            g->drawLine(nx + 3, ny + 8, nx + 3, ny - 2, Col::PINK_DARK);
            g->drawLine(nx + 3, ny - 2, nx + 8, ny, Col::PINK_DARK);
        }
        else if (v.state == FairyState::EATING)
        {
            g->fillCircle(x + 10, y - 2 + bob, 4, Col::RED);
        }
        else if (v.state == FairyState::POOPING)
        {
            g->fillRoundRect(x - 2, y - 58, 5, 12, 2, Col::RED);
            g->fillCircle(x, y - 40, 3, Col::RED);
        }
        else if (v.state == FairyState::CLEANING)
        {
            uint32_t ph = (v.ms / 200) % 4;
            sparkle(g, x - 26, y - 12, 3 + ph, Col::YELLOW);
            sparkle(g, x + 26, y + 6, 6 - ph, Col::WHITE);
            sparkle(g, x + 4, y - 44, 3 + ph, Col::MINT);
        }
        else if (v.hungry && v.state == FairyState::ROAMING)
        {
            g->fillRoundRect(x + 14, y - 56, 28, 20, 9, Col::WHITE);
            g->fillCircle(x + 22, y - 36, 2, Col::WHITE);
            drawFoodIcon(g, ITEM_BERRY, x + 28, y - 46);
        }
    }

    if (v.label)
    {
        int16_t w = (int16_t)(strlen(v.label) * 6);
        g->fillRoundRect(x - w / 2 - 5, y + 48, w + 10, 13, 6, Col::PANEL);
        text(g, v.label, x - w / 2, y + 51, 1, Col::INK);
    }
}

} // namespace SpriteRenderer
