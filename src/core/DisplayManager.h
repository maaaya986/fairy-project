#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Owns QSPI bus, AXS15231B panel and the PSRAM Arduino_Canvas framebuffer.
class DisplayManager
{
public:
    bool begin();

    // Returns true once per frame (~30 FPS); dtMs = time since previous frame.
    bool frameDue(uint32_t nowMs, uint32_t &dtMs);

    Arduino_Canvas *gfx() { return canvas_; }
    void flush() { canvas_->flush(); } // exactly once per frame

private:
    Arduino_DataBus *bus_ = nullptr;
    Arduino_GFX *panel_ = nullptr;
    Arduino_Canvas *canvas_ = nullptr;
    uint32_t lastFrameMs_ = 0;
};
