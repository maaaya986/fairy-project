#include "SceneManager.h"
#include <stdio.h>
#include "Config.h"

void Scene::changeScene(SceneId id) { ctx.scenes->goTo(id); }
void Scene::toast(const char *msg, uint32_t ms) { ctx.scenes->showToast(msg, ms); }

SceneManager::SceneManager(GameContext &ctx)
    : ctx_(ctx),
      main_(ctx),
      forest_(ctx, "Forest", Col::MINT, "Forest map arrives in a later slice"),
      pets_(ctx, "Pets", Col::LAVENDER, "Pet collection arrives in a later slice"),
      play_(ctx, "Play", Col::YELLOW, "Speed of Light arrives in a later slice")
{
}

Scene *SceneManager::sceneFor(SceneId id)
{
    switch (id)
    {
    case SceneId::FOREST: return &forest_;
    case SceneId::PETS: return &pets_;
    case SceneId::PLAY: return &play_;
    default: return &main_;
    }
}

void SceneManager::begin(SceneId first)
{
    current_ = sceneFor(first);
    current_->onEnter();
}

void SceneManager::goTo(SceneId id)
{
    pending_ = id;
    hasPending_ = true;
}

void SceneManager::applyPending()
{
    if (!hasPending_)
        return;
    hasPending_ = false;
    Scene *next = sceneFor(pending_);
    if (next == current_)
        return;
    if (current_)
        current_->onExit();
    current_ = next;
    current_->onEnter();
}

bool SceneManager::addOverlay(Overlay *o)
{
    for (auto &slot : overlays_)
    {
        if (!slot)
        {
            slot = o;
            return true;
        }
    }
    return false;
}

void SceneManager::update(uint32_t dtMs)
{
    applyPending();

    // Fairy events surface as toasts on ANY scene.
    FairyEvent fe;
    char buf[40];
    while (ctx_.fairy->pollEvent(fe))
    {
        switch (fe.type)
        {
        case FairyEventType::WOKE_UP: toast_.show("Good morning! Fairy woke up"); break;
        case FairyEventType::GOT_SICK: toast_.show("Fairy is sick! Pet her", 3000); break;
        case FairyEventType::CURED: toast_.show("Fairy is all better!"); break;
        case FairyEventType::HEALER_BILL:
            snprintf(buf, sizeof(buf), "Healer bill: -%d coins", (int)fe.value);
            toast_.show(buf, 3500);
            break;
        default: break;
        }
    }

    toast_.update(dtMs);
    for (auto *o : overlays_)
        if (o)
            o->update(dtMs);
    if (current_)
        current_->update(dtMs);
}

void SceneManager::handleTouch(const TouchEvent &ev)
{
    for (auto *o : overlays_)
        if (o && o->handleTouch(ev))
            return;
    if (current_)
        current_->handleTouch(ev);
}

void SceneManager::render(Arduino_Canvas *g)
{
    if (current_)
        current_->render(g);
    for (auto *o : overlays_)
        if (o)
            o->render(g);
    toast_.render(g);
}
