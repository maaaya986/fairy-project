#pragma once
#include <stdint.h>

enum ItemId : uint8_t
{
    ITEM_BERRY = 0,
    ITEM_APPLE,
    ITEM_PEACH,
    ITEM_GOLD_BERRY,
    ITEM_GOLD_APPLE,
    ITEM_GOLD_PEACH,
    ITEM_FISH_SMALL,
    ITEM_FISH_MEDIUM,
    ITEM_FISH_BIG,
    ITEM_COUNT
};

enum class ItemCategory : uint8_t
{
    FOOD_FRUIT,
    FOOD_FISH
};

struct ItemDef
{
    uint8_t id;
    const char *name;
    ItemCategory category;
    uint16_t sellPrice;
    uint8_t hungerRestore;
    uint16_t wellFedMinutes;
    uint8_t catchBonus; // % added to pet catch compatibility
};

namespace ItemRegistry {
const ItemDef *get(uint8_t id); // nullptr if invalid
uint8_t count();
} // namespace ItemRegistry
