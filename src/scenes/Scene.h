#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "../core/DisplayManager.h"
#include "../core/TouchManager.h"
#include "../core/TimeManager.h"
#include "../core/SaveManager.h"
#include "../entities/Fairy.h"

enum class SceneId : uint8_t { MAIN_ROOM, FOREST, PETS, PLAY };

class SceneManager;

// Shared handles passed to every scene.
struct GameContext
{
    DisplayManager *display = nullptr;
    TouchManager *touch = nullptr;
    TimeManager *time = nullptr;
    SaveManager *save = nullptr;
    Fairy *fairy = nullptr;
    SceneManager *scenes = nullptr;
};

// Global overlay drawn on top of any scene (e.g. Slice 4 wild pet "!" alert).
class Overlay
{
public:
    virtual ~Overlay() {}
    virtual void update(uint32_t dtMs) { (void)dtMs; }
    virtual bool handleTouch(const TouchEvent &ev) { (void)ev; return false; } // true = consumed
    virtual void render(Arduino_Canvas *g) = 0;
};

class Scene
{
public:
    explicit Scene(GameContext &c) : ctx(c) {}
    virtual ~Scene() {}
    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void update(uint32_t dtMs) = 0;
    virtual void handleTouch(const TouchEvent &ev) = 0;
    virtual void render(Arduino_Canvas *g) = 0;

protected:
    void changeScene(SceneId id);                       // defined in SceneManager.cpp
    void toast(const char *msg, uint32_t ms = 2200);    // defined in SceneManager.cpp
    GameContext &ctx;
};
