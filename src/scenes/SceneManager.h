#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "MainRoomScene.h"
#include "StubScenes.h"
#include "../ui/UIComponents.h"

class SceneManager
{
public:
    explicit SceneManager(GameContext &ctx);

    void begin(SceneId first);
    void goTo(SceneId id); // applied at the start of the next update()
    void update(uint32_t dtMs);
    void handleTouch(const TouchEvent &ev);
    void render(Arduino_Canvas *g);

    void showToast(const char *msg, uint32_t ms = 2200) { toast_.show(msg, ms); }
    bool addOverlay(Overlay *o); // global overlay hook (Slice 4 wild pet alert)

private:
    void applyPending();
    Scene *sceneFor(SceneId id);

    GameContext &ctx_;
    MainRoomScene main_;
    StubScene forest_;
    StubScene pets_;
    StubScene play_;

    Scene *current_ = nullptr;
    SceneId pending_ = SceneId::MAIN_ROOM;
    bool hasPending_ = false;

    Overlay *overlays_[4] = {nullptr, nullptr, nullptr, nullptr};
    Toast toast_;
};
