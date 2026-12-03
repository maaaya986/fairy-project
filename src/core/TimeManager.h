#pragma once
#include <Arduino.h>

// Non-blocking Wi-Fi + NTP. Falls back to millis() elapsed time when offline.
class TimeManager
{
public:
    // fallbackBaseUnix: last known real unix time (from save), 0 if unknown.
    void begin(uint32_t fallbackBaseUnix);
    void update(uint32_t nowMs);

    uint32_t nowUnix() const;
    bool isRealTimeSynced() const { return synced_; }
    // True when nowUnix() is meaningful (real time, or save-based fallback).
    bool hasReference() const { return synced_ || fallbackBase_ > 0; }
    bool isBedtimeHours();

private:
    enum class WifiState : uint8_t { WS_IDLE, WS_CONNECTING, WS_SYNCING, WS_DONE, WS_WAIT_RETRY, WS_OFF };

    void startConnect(uint32_t nowMs);
    void stopWifi();

    WifiState state_ = WifiState::WS_IDLE;
    bool synced_ = false;
    uint32_t fallbackBase_ = 0;
    uint32_t stateSinceMs_ = 0;

    uint32_t cachedHourUnix_ = 0;
    bool cachedBedtime_ = false;
};
