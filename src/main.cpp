#include <Arduino.h>
#include "Config.h"
#include "core/DisplayManager.h"
#include "core/TouchManager.h"
#include "core/TimeManager.h"
#include "core/SaveManager.h"
#include "entities/Fairy.h"
#include "scenes/SceneManager.h"

static GameContext ctx;
static DisplayManager display;
static TouchManager touch;
static TimeManager timeMgr;
static SaveManager save;
static Fairy fairy;
static SceneManager scenes(ctx);

void setup()
{
    Serial.begin(115200);
    display.begin();
    touch.begin();
    save.begin();
    timeMgr.begin(save.data().lastSavedTime);
    fairy.begin(&save, &timeMgr, millis());

    ctx = {&display, &touch, &timeMgr, &save, &fairy, &scenes};
    scenes.begin(SceneId::MAIN_ROOM);
}

void loop()
{
    uint32_t now = millis();
    touch.poll(now);
    timeMgr.update(now);
    save.update(now);

    uint32_t dt;
    if (!display.frameDue(now, dt))
    {
        yield();
        return;
    }
    fairy.update(now, dt);
    scenes.handleTouch(touch.takeEvent(now));
    scenes.update(dt);
    scenes.render(display.gfx());
    display.flush();
}
