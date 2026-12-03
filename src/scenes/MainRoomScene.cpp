#include "MainRoomScene.h"
#include <stdio.h>
#include <math.h>
#include "SceneManager.h"
#include "Config.h"

static const int16_t ROW_H = 40;
static const int16_t HUNGER_X = 270, HUNGER_Y = 140, HUNGER_W = 36, HUNGER_H = 240;

MainRoomScene::MainRoomScene(GameContext &c) : Scene(c)
{
    static const char *labels[NAV_COUNT] = {"Shop", "Forest", "Pets", "Play"};
    static const Icon icons[NAV_COUNT] = {Icon::SHOP, Icon::FOREST, Icon::PETS, Icon::PLAY};
    static const uint16_t colors[NAV_COUNT] = {Col::PINK_DARK, Col::GREEN_DARK, Col::LAVENDER, rgb565(255, 170, 60)};
    for (int i = 0; i < NAV_COUNT; i++)
        nav_[i].setCircle(32, 100 + i * 82, 24, icons[i], labels[i], colors[i]);
    sleepBtn_.setPill(238, 8, 76, 36, "Zz", rgb565(100, 90, 190), Icon::MOON);
}

void MainRoomScene::onEnter()
{
    popup_.close();
    popupKind_ = PopupKind::NONE;
    petAccumPx_ = 0;
    lastEv_ = TouchEvent();
}

void MainRoomScene::onExit() {}

bool MainRoomScene::onFairy(int16_t px, int16_t py) const
{
    int16_t fx = (int16_t)ctx.fairy->x(), fy = (int16_t)ctx.fairy->y();
    return px > fx - 34 && px < fx + 34 && py > fy - 44 && py < fy + 44;
}

// ---------------------------------------------------------------------------
// Update / touch
// ---------------------------------------------------------------------------
void MainRoomScene::update(uint32_t dtMs)
{
    hearts_.update(dtMs);
}

void MainRoomScene::handleTouch(const TouchEvent &ev)
{
    lastEv_ = ev;
    if (popupKind_ != PopupKind::NONE)
    {
        handlePopupTouch(ev);
        return;
    }
    handleMainTouch(ev);
}

void MainRoomScene::handleMainTouch(const TouchEvent &ev)
{
    handlePetting(ev);
    if (!ev.tap)
        return;

    if (nav_[NAV_SHOP].tapped(ev))
    {
        popupKind_ = PopupKind::SHOP;
        popup_.open("Shop", 240, 170);
    }
    else if (nav_[NAV_FOREST].tapped(ev))
        changeScene(SceneId::FOREST);
    else if (nav_[NAV_PETS].tapped(ev))
        changeScene(SceneId::PETS);
    else if (nav_[NAV_PLAY].tapped(ev))
        changeScene(SceneId::PLAY);
    else if (sleepBtn_.tapped(ev))
        handleSleepTap();
    else if (ev.x >= HUNGER_X - 8 && ev.x <= HUNGER_X + HUNGER_W + 8 && ev.y >= HUNGER_Y - 8 &&
             ev.y <= HUNGER_Y + HUNGER_H + 8)
    {
        if (ctx.fairy->isSleeping())
            toast("Shh... she's sleeping");
        else
            openFoodPopup();
    }
    else if (ctx.fairy->hasPoop() && abs(ev.x - (int16_t)ctx.fairy->poopX()) < 24 &&
             abs(ev.y - (int16_t)ctx.fairy->poopY()) < 24)
    {
        if (ctx.fairy->cleanPoop())
        {
            hearts_.spawn(ctx.fairy->poopX(), ctx.fairy->poopY() - 10);
            ctx.save->saveImmediate();
        }
    }
}

void MainRoomScene::handlePetting(const TouchEvent &ev)
{
    if (!ev.down || !ev.isDragging)
    {
        if (!ev.down)
            petAccumPx_ = 0;
        return;
    }
    if (ctx.fairy->isSleeping() || !onFairy(ev.x, ev.y))
        return;
    petAccumPx_ += sqrtf((float)(ev.deltaX * ev.deltaX + ev.deltaY * ev.deltaY));
    if (petAccumPx_ >= Cfg::PET_STROKE_PX)
    {
        petAccumPx_ -= Cfg::PET_STROKE_PX;
        ctx.fairy->pet(millis());
        hearts_.spawn(ctx.fairy->x(), ctx.fairy->y() - 40);
    }
}

void MainRoomScene::handleSleepTap()
{
    if (ctx.fairy->isSleeping())
    {
        toast("Zzz... sweet dreams");
    }
    else if (!ctx.time->isBedtimeHours())
    {
        toast("Bedtime starts at 21:00!");
    }
    else if (!ctx.fairy->startSleep())
    {
        toast("Clock not ready yet");
    }
}

void MainRoomScene::rebuildFoodRows()
{
    foodRowCount_ = 0;
    for (uint8_t id = 0; id < ITEM_COUNT; id++)
        if (ctx.save->data().foodCount[id] > 0)
            foodRows_[foodRowCount_++] = id;
}

void MainRoomScene::openFoodPopup()
{
    rebuildFoodRows();
    int16_t rows = foodRowCount_ ? foodRowCount_ : 2;
    popupKind_ = PopupKind::FOOD;
    popup_.open("Feed the Fairy", 270, 60 + rows * ROW_H + 10);
}

void MainRoomScene::tryFeed(uint8_t id)
{
    FeedResult r = ctx.fairy->feed(id, millis());
    switch (r)
    {
    case FeedResult::OK:
        hearts_.spawn(ctx.fairy->x(), ctx.fairy->y() - 40);
        popup_.close();
        popupKind_ = PopupKind::NONE;
        break;
    case FeedResult::FULL:
        toast("She's not hungry!");
        break;
    case FeedResult::ASLEEP:
        toast("Shh... she's sleeping");
        break;
    case FeedResult::NO_STOCK:
        rebuildFoodRows();
        break;
    }
}

void MainRoomScene::handlePopupTouch(const TouchEvent &ev)
{
    if (popup_.closeTapped(ev))
    {
        popup_.close();
        popupKind_ = PopupKind::NONE;
        return;
    }
    if (popupKind_ == PopupKind::FOOD && ev.tap)
    {
        for (uint8_t i = 0; i < foodRowCount_; i++)
        {
            int16_t ry = popup_.y() + 50 + i * ROW_H;
            if (ev.x >= popup_.x() + 8 && ev.x < popup_.x() + popup_.w() - 8 && ev.y >= ry && ev.y < ry + ROW_H - 4)
            {
                tryFeed(foodRows_[i]);
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------
void MainRoomScene::render(Arduino_Canvas *g)
{
    uint32_t ms = millis();
    Fairy &f = *ctx.fairy;
    bool sleeping = f.isSleeping();

    SpriteRenderer::drawRoom(g, sleeping);

    if (f.hasPoop())
        SpriteRenderer::drawPoop(g, (int16_t)f.poopX(), (int16_t)f.poopY());
    if (f.hasActivePet() && !sleeping)
        SpriteRenderer::drawPetCompanion(g, (int16_t)f.petX(), (int16_t)f.petY(), ms);

    FairyView v;
    v.x = (int16_t)f.x();
    v.y = (int16_t)f.y();
    v.state = f.state();
    v.mood = f.mood();
    v.faceRight = f.facingRight();
    v.hungry = f.hunger() < 30.0f;
    v.ms = ms;
    v.label = Fairy::stateName(f.state());
    SpriteRenderer::drawFairy(g, v);
    hearts_.render(g);

    renderHud(g);
    renderPopup(g);
}

void MainRoomScene::renderHud(Arduino_Canvas *g)
{
    Fairy &f = *ctx.fairy;
    char buf[20];

    // Top bar
    g->fillRect(0, 0, Cfg::SCREEN_W, 52, Col::PANEL);
    g->drawFastHLine(0, 52, Cfg::SCREEN_W, Col::INK);
    g->fillRoundRect(86, 8, 144, 36, 18, Col::INK);
    g->fillRoundRect(88, 10, 140, 32, 16, Col::WHITE);
    SpriteRenderer::drawCoin(g, 106, 26, 11);
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)ctx.save->data().coins);
    SpriteRenderer::textCentered(g, buf, 168, 26, 2, Col::INK);

    sleepBtn_.dimmed = !ctx.time->isBedtimeHours() || f.isSleeping();
    sleepBtn_.render(g, lastEv_);

    // Side columns
    for (int i = 0; i < NAV_COUNT; i++)
        nav_[i].render(g, popupKind_ == PopupKind::NONE ? lastEv_ : TouchEvent());

    // Right column: mood + hunger
    SpriteRenderer::drawFace(g, 288, 92, 12, f.mood());
    SpriteRenderer::textOutlined(g, "Mood", 288, 112, 1);
    SpriteRenderer::drawHungerBar(g, HUNGER_X, HUNGER_Y, HUNGER_W, HUNGER_H, f.hunger(), f.isWellFed());
    snprintf(buf, sizeof(buf), "%d%%", (int)f.hunger());
    SpriteRenderer::textOutlined(g, buf, 288, HUNGER_Y + HUNGER_H + 14, 2);
    SpriteRenderer::textOutlined(g, "Food", 288, HUNGER_Y + HUNGER_H + 32, 1);
}

void MainRoomScene::renderPopup(Arduino_Canvas *g)
{
    if (popupKind_ == PopupKind::NONE)
        return;
    popup_.renderFrame(g, lastEv_);
    int16_t px = popup_.x(), py = popup_.y(), pw = popup_.w();

    if (popupKind_ == PopupKind::SHOP)
    {
        SpriteRenderer::drawIcon(g, Icon::SHOP, px + pw / 2, py + 85, 40, Col::PINK_DARK);
        SpriteRenderer::textCentered(g, "Opening Soon!", px + pw / 2, py + 130, 2, Col::INK);
        return;
    }

    if (foodRowCount_ == 0)
    {
        SpriteRenderer::textCentered(g, "No food in your bag!", px + pw / 2, py + 70, 1, Col::INK);
        SpriteRenderer::textCentered(g, "Find some in the Forest.", px + pw / 2, py + 92, 1, Col::INK);
        return;
    }
    char buf[24];
    for (uint8_t i = 0; i < foodRowCount_; i++)
    {
        const ItemDef *d = ItemRegistry::get(foodRows_[i]);
        int16_t ry = py + 50 + i * ROW_H;
        bool pressed = lastEv_.down && lastEv_.startX >= px && lastEv_.y >= ry && lastEv_.y < ry + ROW_H - 4 &&
                       lastEv_.startY >= ry && lastEv_.startY < ry + ROW_H - 4;
        g->fillRoundRect(px + 8, ry, pw - 16, ROW_H - 4, 12, pressed ? Col::PINK : Col::WALL);
        SpriteRenderer::drawFoodIcon(g, d->id, px + 30, ry + (ROW_H - 4) / 2);
        SpriteRenderer::text(g, d->name, px + 52, ry + 6, 1, Col::INK);
        snprintf(buf, sizeof(buf), "+%d hunger", (int)d->hungerRestore);
        SpriteRenderer::text(g, buf, px + 52, ry + 20, 1, Col::PANEL_DARK);
        snprintf(buf, sizeof(buf), "x%u", (unsigned)ctx.save->data().foodCount[d->id]);
        SpriteRenderer::textRight(g, buf, px + pw - 20, ry + 10, 2, Col::INK);
    }
}
