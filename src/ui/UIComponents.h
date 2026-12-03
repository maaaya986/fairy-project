#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "../core/TouchManager.h"
#include "../render/SpriteRenderer.h"

// Circular or pill-shaped touch button. Fires once per tap (never while held).
struct Button
{
    int16_t x = 0, y = 0, w = 0, h = 0;
    bool circular = false;
    Icon icon = Icon::NONE;
    char label[16] = {0};
    uint16_t color = 0;
    bool dimmed = false;

    void setCircle(int16_t cx, int16_t cy, int16_t r, Icon ic, const char *lbl, uint16_t col);
    void setPill(int16_t px, int16_t py, int16_t pw, int16_t ph, const char *lbl, uint16_t col, Icon ic = Icon::NONE);
    bool contains(int16_t px, int16_t py) const;
    bool tapped(const TouchEvent &ev) const; // press AND release inside, no drag
    bool held(const TouchEvent &ev) const;
    void render(Arduino_Canvas *g, const TouchEvent &ev) const;
};

// Modal popup container: backdrop + panel + title + close button.
class Popup
{
public:
    void open(const char *title, int16_t w, int16_t h);
    void close() { open_ = false; }
    bool isOpen() const { return open_; }

    int16_t x() const { return x_; }
    int16_t y() const { return y_; }
    int16_t w() const { return w_; }
    int16_t h() const { return h_; }
    bool insidePanel(int16_t px, int16_t py) const;
    bool closeTapped(const TouchEvent &ev) const;
    void renderFrame(Arduino_Canvas *g, const TouchEvent &ev);

private:
    bool open_ = false;
    bool dimmedOnce_ = false;
    int16_t x_ = 0, y_ = 0, w_ = 0, h_ = 0;
    char title_[24] = {0};
};

// Non-blocking toast bar (fixed char buffer, no heap).
class Toast
{
public:
    void show(const char *msg, uint32_t durationMs = 2200);
    void update(uint32_t dtMs);
    void render(Arduino_Canvas *g) const;
    bool active() const { return remainingMs_ > 0; }

private:
    char msg_[48] = {0};
    uint32_t remainingMs_ = 0;
    uint32_t totalMs_ = 0;
};
