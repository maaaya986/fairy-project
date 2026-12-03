#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "../ui/UIComponents.h"
#include "../render/Particles.h"
#include "../data/ItemRegistry.h"

class MainRoomScene : public Scene
{
public:
    explicit MainRoomScene(GameContext &c);

    void onEnter() override;
    void onExit() override;
    void update(uint32_t dtMs) override;
    void handleTouch(const TouchEvent &ev) override;
    void render(Arduino_Canvas *g) override;

private:
    enum class PopupKind : uint8_t { NONE, SHOP, FOOD };
    enum { NAV_SHOP, NAV_FOREST, NAV_PETS, NAV_PLAY, NAV_COUNT };

    bool onFairy(int16_t px, int16_t py) const;
    void handleMainTouch(const TouchEvent &ev);
    void handlePopupTouch(const TouchEvent &ev);
    void handleSleepTap();
    void openFoodPopup();
    void rebuildFoodRows();
    void tryFeed(uint8_t itemId);
    void handlePetting(const TouchEvent &ev);

    void renderHud(Arduino_Canvas *g);
    void renderPopup(Arduino_Canvas *g);

    Button nav_[NAV_COUNT];
    Button sleepBtn_;
    Popup popup_;
    PopupKind popupKind_ = PopupKind::NONE;
    HeartParticles hearts_;
    TouchEvent lastEv_;

    float petAccumPx_ = 0;
    uint8_t foodRows_[ITEM_COUNT];
    uint8_t foodRowCount_ = 0;
};
