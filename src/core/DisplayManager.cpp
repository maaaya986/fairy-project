#include "DisplayManager.h"
#include "Config.h"

bool DisplayManager::begin()
{
    pinMode(Pins::BACKLIGHT, OUTPUT);
    digitalWrite(Pins::BACKLIGHT, HIGH);

    bus_ = new Arduino_ESP32QSPI(Pins::QSPI_CS, Pins::QSPI_SCK, Pins::QSPI_D0,
                                 Pins::QSPI_D1, Pins::QSPI_D2, Pins::QSPI_D3);
    panel_ = new Arduino_AXS15231B(bus_, GFX_NOT_DEFINED /* RST */, 0 /* rotation */,
                                   false /* IPS */, Cfg::SCREEN_W, Cfg::SCREEN_H);
    canvas_ = new Arduino_Canvas(Cfg::SCREEN_W, Cfg::SCREEN_H, panel_);

    if (!canvas_->begin())
    {
        Serial.println("ERROR: display/canvas begin() failed (PSRAM?)");
        return false;
    }
    canvas_->fillScreen(Col::BLACK);
    canvas_->flush();
    lastFrameMs_ = millis();
    return true;
}

bool DisplayManager::frameDue(uint32_t nowMs, uint32_t &dtMs)
{
    uint32_t elapsed = nowMs - lastFrameMs_;
    if (elapsed < Cfg::FRAME_MS)
    {
        return false;
    }
    lastFrameMs_ = nowMs;
    dtMs = elapsed > 100 ? 100 : elapsed;
    return true;
}
