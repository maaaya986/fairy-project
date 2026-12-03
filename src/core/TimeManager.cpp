#include "TimeManager.h"
#include <WiFi.h>
#include <time.h>
#include "Config.h"
#include "Secrets.h"

void TimeManager::begin(uint32_t fallbackBaseUnix)
{
    fallbackBase_ = fallbackBaseUnix;
    // Set TZ immediately so localtime() is correct as soon as time is valid.
    setenv("TZ", Cfg::TIMEZONE_POSIX, 1);
    tzset();
    if (strlen(WIFI_SSID) == 0)
    {
        state_ = WifiState::WS_OFF;
        Serial.println("[Time] No Wi-Fi configured, using millis() fallback");
    }
}

uint32_t TimeManager::nowUnix() const
{
    if (synced_)
    {
        return (uint32_t)time(nullptr);
    }
    return fallbackBase_ + millis() / 1000UL;
}

void TimeManager::startConnect(uint32_t nowMs)
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD); // returns immediately; we poll status
    state_ = WifiState::WS_CONNECTING;
    stateSinceMs_ = nowMs;
}

void TimeManager::stopWifi()
{
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

void TimeManager::update(uint32_t nowMs)
{
    switch (state_)
    {
    case WifiState::WS_OFF:
        break;
    case WifiState::WS_IDLE:
        startConnect(nowMs);
        break;
    case WifiState::WS_CONNECTING:
        if (WiFi.status() == WL_CONNECTED)
        {
            configTzTime(Cfg::TIMEZONE_POSIX, Cfg::NTP_SERVER_1, Cfg::NTP_SERVER_2);
            state_ = WifiState::WS_SYNCING;
            stateSinceMs_ = nowMs;
        }
        else if (nowMs - stateSinceMs_ > Cfg::WIFI_CONNECT_TIMEOUT_MS)
        {
            stopWifi();
            state_ = WifiState::WS_WAIT_RETRY;
            stateSinceMs_ = nowMs;
        }
        break;
    case WifiState::WS_SYNCING:
        if ((uint32_t)time(nullptr) > Cfg::VALID_UNIX_MIN)
        {
            synced_ = true;
            Serial.println("[Time] NTP synced");
            stopWifi();
            state_ = WifiState::WS_DONE;
            stateSinceMs_ = nowMs;
        }
        else if (nowMs - stateSinceMs_ > Cfg::WIFI_CONNECT_TIMEOUT_MS)
        {
            stopWifi();
            state_ = WifiState::WS_WAIT_RETRY;
            stateSinceMs_ = nowMs;
        }
        break;
    case WifiState::WS_DONE:
        if (nowMs - stateSinceMs_ > Cfg::NTP_RESYNC_INTERVAL_MS)
        {
            startConnect(nowMs);
        }
        break;
    case WifiState::WS_WAIT_RETRY:
        if (nowMs - stateSinceMs_ > Cfg::WIFI_RETRY_INTERVAL_MS)
        {
            startConnect(nowMs);
        }
        break;
    }
}

bool TimeManager::isBedtimeHours()
{
#ifdef DEBUG_UNLOCK_SLEEP
    return true;
#else
    if (!synced_)
    {
        return false;
    }
    time_t t = time(nullptr);
    if ((uint32_t)t == cachedHourUnix_)
    {
        return cachedBedtime_;
    }
    cachedHourUnix_ = (uint32_t)t;
    struct tm lt;
    localtime_r(&t, &lt);
    cachedBedtime_ = (lt.tm_hour >= Cfg::BEDTIME_START_HOUR) || (lt.tm_hour < Cfg::BEDTIME_END_HOUR);
    return cachedBedtime_;
#endif
}
