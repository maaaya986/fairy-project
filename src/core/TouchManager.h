#pragma once
#include <Arduino.h>

// Per-frame touch snapshot. Edge flags are true for exactly ONE frame.
struct TouchEvent
{
    bool down = false;         // finger currently on glass
    bool justPressed = false;  // edge: press confirmed this frame
    bool justReleased = false; // edge: release confirmed this frame
    bool tap = false;          // edge: released without dragging, short press (fires once)
    bool isDragging = false;   // finger down and moved past drag threshold
    int16_t x = 0, y = 0;      // current (or last known) position
    int16_t startX = 0, startY = 0;
    int16_t deltaX = 0, deltaY = 0; // movement accumulated since previous frame
    float pathLength = 0;           // total path travelled since press (px)
    uint32_t heldMs = 0;
};

class TouchManager
{
public:
    void begin();
    // Call every loop; internally rate-limited and non-blocking.
    void poll(uint32_t nowMs);
    // Call once per frame: returns snapshot and clears edge flags / deltas.
    TouchEvent takeEvent(uint32_t nowMs);

private:
    bool readRaw(int16_t &x, int16_t &y);

    TouchEvent cur_;
    uint32_t lastPollMs_ = 0;
    uint32_t pressMs_ = 0;
    uint8_t pressCount_ = 0;
    uint8_t releaseCount_ = 0;
    bool dragging_ = false;
    int16_t lastX_ = 0, lastY_ = 0;
};
