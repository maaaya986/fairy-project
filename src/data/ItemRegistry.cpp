#include "ItemRegistry.h"

static const ItemDef ITEMS[ITEM_COUNT] = {
    // id, name, category, sell, hunger, wellFedMin, catchBonus
    {ITEM_BERRY, "Berry", ItemCategory::FOOD_FRUIT, 5, 15, 30, 10},
    {ITEM_APPLE, "Apple", ItemCategory::FOOD_FRUIT, 8, 15, 30, 10},
    {ITEM_PEACH, "Peach", ItemCategory::FOOD_FRUIT, 12, 15, 30, 10},
    {ITEM_GOLD_BERRY, "Golden Berry", ItemCategory::FOOD_FRUIT, 15, 60, 240, 30},
    {ITEM_GOLD_APPLE, "Golden Apple", ItemCategory::FOOD_FRUIT, 24, 60, 240, 30},
    {ITEM_GOLD_PEACH, "Golden Peach", ItemCategory::FOOD_FRUIT, 36, 60, 240, 30},
    {ITEM_FISH_SMALL, "Small Fish", ItemCategory::FOOD_FISH, 10, 25, 60, 0},
    {ITEM_FISH_MEDIUM, "Medium Fish", ItemCategory::FOOD_FISH, 18, 40, 120, 0},
    {ITEM_FISH_BIG, "Big Fish", ItemCategory::FOOD_FISH, 40, 70, 240, 0},
};

const ItemDef *ItemRegistry::get(uint8_t id)
{
    return id < ITEM_COUNT ? &ITEMS[id] : nullptr;
}

uint8_t ItemRegistry::count()
{
    return ITEM_COUNT;
}
