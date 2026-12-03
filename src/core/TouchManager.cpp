#include "TouchManager.h"
#include <Wire.h>
#include <math.h>
#include "Config.h"

static const uint8_t AXS_READ_CMD[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00, 0x00, 0x08};

void TouchManager::begin()
{
    Wire.begin(Pins::TOUCH_SDA, Pins::TOUCH_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(5);
}

bool TouchManager::readRaw(int16_t &x, int16_t &y)
{
    Wire.beginTransmission(Pins::TOUCH_ADDR);
    Wire.write(AXS_READ_CMD, sizeof(AXS_READ_CMD));
    if (Wire.endTransmission() != 0)
    {
        return false;
    }
    if (Wire.requestFrom((uint8_t)Pins::TOUCH_ADDR, (uint8_t)8) != 8)
    {
        return false;
    }
    uint8_t buf[8];
    for (int i = 0; i < 8; i++)
    {
        buf[i] = Wire.read();
    }
    uint8_t points = buf[1];
    if (points == 0 || points > 5)
    {
        return false;
    }
    int16_t px = (int16_t)(((buf[2] & 0x0F) << 8) | buf[3]);
    int16_t py = (int16_t)(((buf[4] & 0x0F) << 8) | buf[5]);
    if (px >= Cfg::SCREEN_W || py >= Cfg::SCREEN_H)
    {
        return false;
    }
    x = px;
    y = py;
    return true;
}

void TouchManager::poll(uint32_t nowMs)
{
    if (nowMs - lastPollMs_ < Cfg::TOUCH_POLL_MS)
    {
        return;
    }
    lastPollMs_ = nowMs;

    int16_t x = 0, y = 0;
    bool touched = readRaw(x, y);

    if (touched)
    {
        releaseCount_ = 0;
        if (!cur_.down)
        {
            if (++pressCount_ >= Cfg::TOUCH_PRESS_DEBOUNCE)
            {
                cur_.down = true;
                cur_.justPressed = true;
                cur_.startX = x;
                cur_.startY = y;
                cur_.pathLength = 0;
                dragging_ = false;
                pressMs_ = nowMs;
                lastX_ = x;
                lastY_ = y;
                cur_.x = x;
                cur_.y = y;
            }
        }
        else
        {
            int16_t dx = x - lastX_;
            int16_t dy = y - lastY_;
            cur_.deltaX += dx;
            cur_.deltaY += dy;
            cur_.pathLength += sqrtf((float)(dx * dx + dy * dy));
            lastX_ = x;
            lastY_ = y;
            cur_.x = x;
            cur_.y = y;
            if (!dragging_)
            {
                int32_t sx = x - cur_.startX;
                int32_t sy = y - cur_.startY;
                if (sx * sx + sy * sy > (int32_t)Cfg::DRAG_THRESHOLD_PX * Cfg::DRAG_THRESHOLD_PX)
                {
                    dragging_ = true;
                }
            }
        }
    }
    else
    {
        pressCount_ = 0;
        if (cur_.down && ++releaseCount_ >= Cfg::TOUCH_RELEASE_DEBOUNCE)
        {
            cur_.down = false;
            cur_.justReleased = true;
            cur_.tap = !dragging_ && (nowMs - pressMs_) < Cfg::TAP_MAX_MS;
            cur_.heldMs = nowMs - pressMs_;
            releaseCount_ = 0;
        }
    }
}

TouchEvent TouchManager::takeEvent(uint32_t nowMs)
{
    TouchEvent out = cur_;
    out.isDragging = cur_.down && dragging_;
    if (cur_.down)
    {
        out.heldMs = nowMs - pressMs_;
    }
    cur_.justPressed = false;
    cur_.justReleased = false;
    cur_.tap = false;
    cur_.deltaX = 0;
    cur_.deltaY = 0;
    return out;
}
