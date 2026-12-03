#include "SaveManager.h"
#include <string.h>
#include "Config.h"
#include "../data/ItemRegistry.h"

static const char *NVS_NAMESPACE = "fairy";
static const char *NVS_KEY = "save";

void SaveManager::loadDefaults()
{
    memset(&data_, 0, sizeof(data_));
    data_.version = SAVE_VERSION;
    data_.hunger = Cfg::START_HUNGER;
    data_.happiness = Cfg::START_HAPPINESS;
    data_.activePetId = NO_ACTIVE_PET;
    data_.foodCount[ITEM_BERRY] = Cfg::STARTER_BERRIES;
}

void SaveManager::begin()
{
    prefs_.begin(NVS_NAMESPACE, false);
    loadDefaults();

    size_t len = prefs_.getBytesLength(NVS_KEY);
    if (len > 0)
    {
        uint8_t tmp[sizeof(SaveData)];
        size_t n = len < sizeof(tmp) ? len : sizeof(tmp);
        memset(tmp, 0, sizeof(tmp));
        prefs_.getBytes(NVS_KEY, tmp, n);
        if (tmp[0] == SAVE_VERSION)
        {
            // Same version: copy over defaults (tolerates shorter older blobs).
            memcpy(&data_, tmp, sizeof(SaveData));
            Serial.printf("[Save] Loaded %u bytes\n", (unsigned)len);
        }
        else
        {
            Serial.printf("[Save] Unknown version %u, starting fresh\n", tmp[0]);
            dirty_ = true;
        }
    }
    else
    {
        Serial.println("[Save] Fresh save created");
        dirty_ = true;
    }
    lastSaveMs_ = millis();
}

void SaveManager::saveImmediate()
{
    prefs_.putBytes(NVS_KEY, &data_, sizeof(SaveData));
    dirty_ = false;
    lastSaveMs_ = millis();
}

void SaveManager::update(uint32_t nowMs)
{
    if (!dirty_ || deferred_)
    {
        return;
    }
    if (nowMs - lastSaveMs_ >= Cfg::AUTOSAVE_INTERVAL_MS)
    {
        saveImmediate();
    }
}

void SaveManager::setAutosaveDeferred(bool defer)
{
    deferred_ = defer;
    if (!defer && dirty_)
    {
        saveImmediate(); // flush the save that was held back
    }
}
