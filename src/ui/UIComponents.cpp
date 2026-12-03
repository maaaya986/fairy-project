#include "UIComponents.h"
#include <string.h>
#include <stdio.h>
#include "Config.h"

// ---------------------------------------------------------------------------
// Button
// ---------------------------------------------------------------------------
void Button::setCircle(int16_t cx, int16_t cy, int16_t r, Icon ic, const char *lbl, uint16_t col)
{
    x = cx - r;
    y = cy - r;
    w = h = 2 * r;
    circular = true;
    icon = ic;
    color = col;
    snprintf(label, sizeof(label), "%s", lbl);
}

void Button::setPill(int16_t px, int16_t py, int16_t pw, int16_t ph, const char *lbl, uint16_t col, Icon ic)
{
    x = px;
    y = py;
    w = pw;
    h = ph;
    circular = false;
    icon = ic;
    color = col;
    snprintf(label, sizeof(label), "%s", lbl);
}

bool Button::contains(int16_t px, int16_t py) const
{
    if (!circular)
        return px >= x && px < x + w && py >= y && py < y + h;
    int32_t r = w / 2;
    int32_t dx = px - (x + r), dy = py - (y + r);
    return dx * dx + dy * dy <= r * r;
}

bool Button::tapped(const TouchEvent &ev) const
{
    return ev.tap && contains(ev.startX, ev.startY) && contains(ev.x, ev.y);
}

bool Button::held(const TouchEvent &ev) const
{
    return ev.down && contains(ev.startX, ev.startY) && contains(ev.x, ev.y);
}

void Button::render(Arduino_Canvas *g, const TouchEvent &ev) const
{
    bool pressed = held(ev);
    int16_t off = pressed ? 2 : 0;
    uint16_t face = dimmed ? Col::GREY : color;
    uint16_t edge = dimmed ? Col::PANEL_DARK : Col::INK;

    if (circular)
    {
        int16_t r = w / 2;
        int16_t cx = x + r, cy = y + r;
        g->fillCircle(cx, cy + 3 - off, r, edge);
        g->fillCircle(cx, cy + off, r, edge);
        g->fillCircle(cx, cy + off, r - 2, face);
        g->fillCircle(cx - r / 3, cy - r / 3 + off, r / 5, Col::WHITE); // gloss
        SpriteRenderer::drawIcon(g, icon, cx, cy + off, r, dimmed ? Col::PANEL_DARK : Col::WHITE);
        if (label[0])
        {
            SpriteRenderer::textOutlined(g, label, cx, cy + r + 9, 1);
        }
    }
    else
    {
        int16_t rad = h / 2;
        g->fillRoundRect(x, y + 3 - off, w, h, rad, edge);
        g->fillRoundRect(x, y + off, w, h, rad, edge);
        g->fillRoundRect(x + 2, y + 2 + off, w - 4, h - 4, rad - 2, face);
        int16_t tx = x + w / 2;
        if (icon != Icon::NONE)
        {
            SpriteRenderer::drawIcon(g, icon, x + rad, y + h / 2 + off, rad, dimmed ? Col::PANEL_DARK : Col::WHITE);
            tx = x + rad + (w - rad) / 2;
        }
        SpriteRenderer::textCentered(g, label, tx, y + h / 2 + off, 2, dimmed ? Col::PANEL_DARK : Col::WHITE);
    }
}

// ---------------------------------------------------------------------------
// Popup
// ---------------------------------------------------------------------------
void Popup::open(const char *title, int16_t w, int16_t h)
{
    open_ = true;
    w_ = w;
    h_ = h;
    x_ = (Cfg::SCREEN_W - w) / 2;
    y_ = (Cfg::SCREEN_H - h) / 2;
    snprintf(title_, sizeof(title_), "%s", title);
}

bool Popup::insidePanel(int16_t px, int16_t py) const
{
    return px >= x_ && px < x_ + w_ && py >= y_ && py < y_ + h_;
}

bool Popup::closeTapped(const TouchEvent &ev) const
{
    if (!open_ || !ev.tap)
        return false;
    int32_t cx = x_ + w_ - 22, cy = y_ + 22;
    int32_t dx = ev.x - cx, dy = ev.y - cy;
    bool onX = dx * dx + dy * dy <= 20 * 20;
    return onX || !insidePanel(ev.x, ev.y); // X button or tap on the backdrop
}

void Popup::renderFrame(Arduino_Canvas *g, const TouchEvent &ev)
{
    (void)ev;
    SpriteRenderer::dimScreen(g);
    g->fillRoundRect(x_ - 2, y_ - 2, w_ + 4, h_ + 4, 20, Col::INK);
    g->fillRoundRect(x_, y_, w_, h_, 18, Col::PANEL);
    g->fillRoundRect(x_ + 6, y_ + 6, w_ - 12, 32, 14, Col::PINK);
    SpriteRenderer::textCentered(g, title_, x_ + w_ / 2 - 8, y_ + 22, 2, Col::WHITE);
    int16_t cx = x_ + w_ - 22, cy = y_ + 22;
    g->fillCircle(cx, cy, 13, Col::PINK_DARK);
    SpriteRenderer::drawIcon(g, Icon::CLOSE, cx, cy, 20, Col::WHITE);
}

// ---------------------------------------------------------------------------
// Toast
// ---------------------------------------------------------------------------
void Toast::show(const char *msg, uint32_t durationMs)
{
    snprintf(msg_, sizeof(msg_), "%s", msg);
    remainingMs_ = totalMs_ = durationMs;
}

void Toast::update(uint32_t dtMs)
{
    remainingMs_ = remainingMs_ > dtMs ? remainingMs_ - dtMs : 0;
}

void Toast::render(Arduino_Canvas *g) const
{
    if (remainingMs_ == 0)
        return;
    int16_t w = (int16_t)(strlen(msg_) * 12) + 28;
    if (w > Cfg::SCREEN_W - 8)
        w = Cfg::SCREEN_W - 8;
    int16_t x = (Cfg::SCREEN_W - w) / 2;
    // slide up on appear
    uint32_t age = totalMs_ - remainingMs_;
    int16_t slide = age < 150 ? (int16_t)((150 - age) / 6) : 0;
    int16_t y = 420 + slide;
    g->fillRoundRect(x - 2, y - 2, w + 4, 38, 19, Col::INK);
    g->fillRoundRect(x, y, w, 34, 17, Col::PANEL);
    SpriteRenderer::textCentered(g, msg_, Cfg::SCREEN_W / 2, y + 17, 2, Col::INK);
}
