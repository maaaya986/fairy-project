#pragma once
#include <Arduino.h>
#include <Preferences.h>

#define SAVE_VERSION 1
#define FOOD_SLOTS 12
#define PET_SLOTS 32
#define TREE_COUNT 3
#define CRATE_COUNT 6
#define NO_ACTIVE_PET 0xFF

#pragma pack(push, 1)
struct MarketCrate
{
    uint8_t itemId;
    uint8_t quantity;
    uint16_t coinsPending;
    uint32_t listedTime;
    uint32_t lastCheckTime;
};

// ONE packed struct, written via Preferences::putBytes().
struct SaveData
{
    uint8_t version;

    // Economy
    uint32_t coins;

    // Fairy stats
    float hunger;    // 0-100
    float happiness; // 0-100
    uint32_t wellFedUntil;

    // Sickness
    uint8_t isSick;
    uint32_t sickStartTime;
    uint8_t sickCaredToday; // bitmask of sickness days (bit0 = day 1, bit1 = day 2) cared for

    // Sleep
    uint8_t isSleeping;
    uint32_t sleepWakeTime;

    // Hygiene
    uint8_t hasPoop;
    uint32_t poopSpawnTime;
    uint32_t nextPoopTime;

    // Clock
    uint32_t lastSavedTime;

    // Inventory (indexed by ItemId)
    uint16_t foodCount[FOOD_SLOTS];

    // Pets
    uint32_t petsOwnedMask;
    uint8_t petBestCompat[PET_SLOTS];
    uint8_t activePetId; // NO_ACTIVE_PET when none

    // Forest
    uint32_t treeLastGrowTime[TREE_COUNT];
    uint8_t treeFruitCount[TREE_COUNT];
    uint8_t treeGoldenMask[TREE_COUNT];
    MarketCrate crates[CRATE_COUNT];

    // Phase 2 wardrobe (reserved from Day 1)
    uint8_t equippedTop, equippedBottom, equippedDress, equippedHorns;
    uint32_t ownedClothesMask;

    uint8_t reserved[16];
};
#pragma pack(pop)

class SaveManager
{
public:
    void begin();
    SaveData &data() { return data_; }

    void markDirty() { dirty_ = true; }
    bool isDirty() const { return dirty_; }
    void saveImmediate();                 // milestone actions
    void update(uint32_t nowMs);          // periodic autosave (only if dirty)
    void setAutosaveDeferred(bool defer); // true during timing minigames

private:
    void loadDefaults();

    Preferences prefs_;
    SaveData data_;
    bool dirty_ = false;
    bool deferred_ = false;
    uint32_t lastSaveMs_ = 0;
};
