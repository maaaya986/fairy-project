#pragma once
#include <stdint.h>

// ---------------------------------------------------------------------------
// Debug flags
// ---------------------------------------------------------------------------
// Uncomment to unlock the Sleep button at any time of day (daytime testing).
// #define DEBUG_UNLOCK_SLEEP

// ---------------------------------------------------------------------------
// Hardware (see HARDWARE.md - non-negotiable)
// ---------------------------------------------------------------------------
namespace Pins {
constexpr int QSPI_CS = 45;
constexpr int QSPI_SCK = 47;
constexpr int QSPI_D0 = 21;
constexpr int QSPI_D1 = 48;
constexpr int QSPI_D2 = 40;
constexpr int QSPI_D3 = 39;
constexpr int BACKLIGHT = 1;
constexpr int TOUCH_SDA = 4;
constexpr int TOUCH_SCL = 8;
constexpr uint8_t TOUCH_ADDR = 0x3B;
} // namespace Pins

// ---------------------------------------------------------------------------
// Screen / layout
// ---------------------------------------------------------------------------
namespace Cfg {
constexpr int16_t SCREEN_W = 320;
constexpr int16_t SCREEN_H = 480;
constexpr uint32_t FRAME_MS = 33; // ~30 FPS

// Main room center stage
constexpr int16_t STAGE_X0 = 64;
constexpr int16_t STAGE_X1 = 256;
constexpr int16_t STAGE_Y0 = 56;
constexpr int16_t STAGE_Y1 = 470;
constexpr int16_t ROAM_X0 = 100;
constexpr int16_t ROAM_X1 = 220;
constexpr int16_t ROAM_Y0 = 260;
constexpr int16_t ROAM_Y1 = 400;
constexpr int16_t RUG_CX = 160;
constexpr int16_t RUG_CY = 385;

// Touch
constexpr uint32_t TOUCH_POLL_MS = 10;
constexpr uint8_t TOUCH_PRESS_DEBOUNCE = 2;   // consecutive polls to confirm press
constexpr uint8_t TOUCH_RELEASE_DEBOUNCE = 3; // consecutive polls to confirm release
constexpr int16_t DRAG_THRESHOLD_PX = 12;
constexpr uint32_t TAP_MAX_MS = 600;

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------
constexpr const char *TIMEZONE_POSIX = "IST-2IDT,M3.4.4/26,M10.5.0";
constexpr const char *NTP_SERVER_1 = "pool.ntp.org";
constexpr const char *NTP_SERVER_2 = "time.nist.gov";
constexpr uint8_t BEDTIME_START_HOUR = 21;
constexpr uint8_t BEDTIME_END_HOUR = 5;
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 5UL * 60UL * 1000UL;
constexpr uint32_t NTP_RESYNC_INTERVAL_MS = 6UL * 60UL * 60UL * 1000UL;
constexpr uint32_t VALID_UNIX_MIN = 1700000000UL; // anything after this = real time

// ---------------------------------------------------------------------------
// Save system
// ---------------------------------------------------------------------------
constexpr uint32_t AUTOSAVE_INTERVAL_MS = 4UL * 60UL * 1000UL;

// ---------------------------------------------------------------------------
// Game balance
// ---------------------------------------------------------------------------
constexpr float HUNGER_DECAY_PER_HOUR = 4.0f;
constexpr float HUNGER_DECAY_SLEEP_PER_HOUR = 2.0f;
constexpr float HAPPY_DECAY_PER_HOUR = 2.5f;
constexpr float HAPPY_EXTRA_LOW_HUNGER_PER_HOUR = 3.0f;
constexpr float HAPPY_EXTRA_POOP_PER_HOUR = 2.0f;
constexpr float LOW_HUNGER_THRESHOLD = 20.0f;

constexpr float SICK_HAPPINESS_THRESHOLD = 20.0f;
constexpr uint32_t SICK_DURATION_SEC = 48UL * 3600UL;
constexpr float SICK_CARE_HUNGER_MIN = 50.0f;
constexpr uint8_t SICK_CARE_STROKES_PER_DAY = 5;
constexpr float POST_SICK_HAPPINESS = 40.0f;
constexpr uint16_t HEALER_BILL_MIN = 50;
constexpr uint16_t HEALER_BILL_MAX = 100;

constexpr uint32_t SLEEP_DURATION_SEC = 6UL * 3600UL;
constexpr uint8_t SLEEP_HAPPY_BONUS_MIN = 10;
constexpr uint8_t SLEEP_HAPPY_BONUS_MAX = 15;

constexpr uint32_t POOP_INTERVAL_MIN_SEC = 3UL * 3600UL;
constexpr uint32_t POOP_INTERVAL_MAX_SEC = 5UL * 3600UL;
constexpr uint32_t POOP_SELFCLEAN_SEC = 90UL * 60UL;
constexpr uint8_t CLEAN_HAPPY_BONUS_MIN = 3;
constexpr uint8_t CLEAN_HAPPY_BONUS_MAX = 5;
constexpr float SELFCLEAN_HAPPY_PENALTY = 3.0f;

constexpr uint32_t WELL_FED_CAP_SEC = 8UL * 3600UL;
constexpr uint32_t MAX_CATCHUP_SEC = 7UL * 24UL * 3600UL;

constexpr float PET_STROKE_PX = 90.0f;
constexpr float PET_HAPPY_PER_STROKE = 1.5f;

constexpr uint8_t STARTER_BERRIES = 3;
constexpr float START_HUNGER = 70.0f;
constexpr float START_HAPPINESS = 70.0f;

// Idle AI
constexpr uint32_t AI_MIN_MS = 20000;
constexpr uint32_t AI_MAX_MS = 45000;
constexpr uint32_t EAT_MS = 3000;
constexpr uint32_t BEING_PET_MS = 1400;
constexpr uint32_t POOPING_MS = 3000;
constexpr uint32_t CLEANING_MS = 3500;
constexpr float FAIRY_SPEED_PX_S = 26.0f;
} // namespace Cfg

// ---------------------------------------------------------------------------
// Color palette (RGB565)
// ---------------------------------------------------------------------------
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace Col {
constexpr uint16_t WHITE = 0xFFFF;
constexpr uint16_t BLACK = 0x0000;
constexpr uint16_t INK = rgb565(60, 40, 70);
constexpr uint16_t WALL = rgb565(255, 224, 236);
constexpr uint16_t WALL_STRIPE = rgb565(250, 208, 224);
constexpr uint16_t WALL_NIGHT = rgb565(70, 60, 110);
constexpr uint16_t WALL_STRIPE_NIGHT = rgb565(62, 52, 100);
constexpr uint16_t FLOOR = rgb565(222, 170, 120);
constexpr uint16_t FLOOR_LINE = rgb565(196, 144, 98);
constexpr uint16_t FLOOR_NIGHT = rgb565(96, 70, 80);
constexpr uint16_t FLOOR_LINE_NIGHT = rgb565(80, 58, 70);
constexpr uint16_t RUG = rgb565(186, 140, 220);
constexpr uint16_t RUG_INNER = rgb565(230, 190, 245);
constexpr uint16_t SKY = rgb565(160, 220, 250);
constexpr uint16_t SKY_NIGHT = rgb565(20, 24, 60);
constexpr uint16_t WOOD = rgb565(160, 110, 80);
constexpr uint16_t PANEL = rgb565(255, 244, 250);
constexpr uint16_t PANEL_DARK = rgb565(120, 90, 140);
constexpr uint16_t PINK = rgb565(255, 140, 180);
constexpr uint16_t PINK_DARK = rgb565(230, 100, 150);
constexpr uint16_t LAVENDER = rgb565(190, 160, 240);
constexpr uint16_t MINT = rgb565(150, 230, 190);
constexpr uint16_t GREEN = rgb565(90, 210, 110);
constexpr uint16_t GREEN_DARK = rgb565(50, 150, 80);
constexpr uint16_t YELLOW = rgb565(255, 220, 90);
constexpr uint16_t GOLD = rgb565(255, 190, 40);
constexpr uint16_t RED = rgb565(240, 80, 80);
constexpr uint16_t SKIN = rgb565(255, 224, 200);
constexpr uint16_t SKIN_SICK = rgb565(214, 236, 200);
constexpr uint16_t HAIR = rgb565(150, 100, 210);
constexpr uint16_t WING = rgb565(200, 240, 255);
constexpr uint16_t DRESS = rgb565(255, 130, 190);
constexpr uint16_t DRESS_SICK = rgb565(190, 200, 210);
constexpr uint16_t POOP_BROWN = rgb565(140, 90, 50);
constexpr uint16_t GREY = rgb565(170, 160, 180);
constexpr uint16_t SHADOW = rgb565(190, 140, 130);
} // namespace Col
