#include "Fairy.h"
#include <math.h>
#include "Config.h"
#include "../data/ItemRegistry.h"

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static float rndRange(float lo, float hi)
{
    return lo + (hi - lo) * ((float)random(0, 10001) / 10000.0f);
}

// ---------------------------------------------------------------------------
// Setup / queries
// ---------------------------------------------------------------------------
void Fairy::begin(SaveManager *save, TimeManager *time, uint32_t nowMs)
{
    save_ = save;
    time_ = time;
    SaveData &s = save_->data();
    lastProcessedUnix_ = s.lastSavedTime;

    x_ = targetX_ = Cfg::RUG_CX;
    y_ = targetY_ = Cfg::RUG_CY - 40;
    petX_ = x_ + 34;
    petY_ = y_ + 10;
    if (s.hasPoop)
    {
        poopX_ = Cfg::RUG_CX + 30;
        poopY_ = Cfg::RUG_CY + 10;
    }
    state_ = s.isSleeping ? FairyState::SLEEPING : (s.isSick ? FairyState::SICK : FairyState::ROAMING);
    nextAiMs_ = nowMs + 3000;
    nextWaypointMs_ = nowMs + 1500;

    tickTime(); // offline catch-up
    events_[0] = FairyEvent();
    eventCount_ = 0; // don't toast startup catch-up noise except via pollEvent below
}

Mood Fairy::mood() const
{
    float h = save_->data().happiness;
    if (h >= 60.0f)
        return Mood::HAPPY;
    if (h >= 30.0f)
        return Mood::NEUTRAL;
    return Mood::SAD;
}

bool Fairy::isWellFed() const
{
    return time_->hasReference() && time_->nowUnix() < save_->data().wellFedUntil;
}

const char *Fairy::stateName(FairyState s)
{
    switch (s)
    {
    case FairyState::ROAMING: return "Wandering";
    case FairyState::DANCING: return "Dancing";
    case FairyState::TALKING_ON_PHONE: return "On the phone";
    case FairyState::PLAYING_WITH_PET: return "Playing";
    case FairyState::POUTING: return "Pouting";
    case FairyState::POOPING: return "Oops!";
    case FairyState::CLEANING: return "Cleaning";
    case FairyState::SLEEPING: return "Sleeping";
    case FairyState::SICK: return "Sick";
    case FairyState::EATING: return "Yum!";
    case FairyState::BEING_PET: return "Aww!";
    }
    return "";
}

void Fairy::pushEvent(FairyEventType type, int16_t value)
{
    if (eventCount_ < 4)
    {
        events_[eventCount_].type = type;
        events_[eventCount_].value = value;
        eventCount_++;
    }
}

bool Fairy::pollEvent(FairyEvent &out)
{
    if (eventCount_ == 0)
        return false;
    out = events_[0];
    for (uint8_t i = 1; i < eventCount_; i++)
        events_[i - 1] = events_[i];
    eventCount_--;
    return true;
}

// ---------------------------------------------------------------------------
// Timed simulation (stats, sleep, sickness, poop) - shared by live + catch-up
// ---------------------------------------------------------------------------
void Fairy::tickTime()
{
    if (!time_->hasReference())
        return;
    uint32_t now = time_->nowUnix();
    SaveData &s = save_->data();
    if (lastProcessedUnix_ == 0)
    {
        lastProcessedUnix_ = now; // fresh save: start counting from first valid clock
        if (s.nextPoopTime == 0)
            scheduleNextPoop(now);
    }
    if (now < lastProcessedUnix_)
    {
        lastProcessedUnix_ = now; // clock went backwards; resync without penalty
        return;
    }
    uint32_t el = now - lastProcessedUnix_;
    if (el == 0)
        return;
    if (el > Cfg::MAX_CATCHUP_SEC)
    {
        lastProcessedUnix_ = now - Cfg::MAX_CATCHUP_SEC;
        el = Cfg::MAX_CATCHUP_SEC;
    }

    if (el <= 3)
    {
        step(now, el, true);
    }
    else
    {
        uint32_t t = lastProcessedUnix_;
        while (t < now)
        {
            uint32_t d = (now - t) < 60 ? (now - t) : 60;
            t += d;
            step(t, d, false);
        }
        if (s.isSleeping)
            state_ = FairyState::SLEEPING;
    }
    lastProcessedUnix_ = now;
    s.lastSavedTime = now;
}

void Fairy::scheduleNextPoop(uint32_t t)
{
    save_->data().nextPoopTime =
        t + (uint32_t)random((long)Cfg::POOP_INTERVAL_MIN_SEC, (long)Cfg::POOP_INTERVAL_MAX_SEC + 1);
}

void Fairy::wakeUp()
{
    SaveData &s = save_->data();
    s.isSleeping = 0;
    s.happiness = clampf(s.happiness + (float)random(Cfg::SLEEP_HAPPY_BONUS_MIN, Cfg::SLEEP_HAPPY_BONUS_MAX + 1), 0, 100);
    pushEvent(FairyEventType::WOKE_UP);
    state_ = FairyState::ROAMING;
    nextAiMs_ = millis() + 3000;
    save_->markDirty();
}

void Fairy::getSick(uint32_t t)
{
    SaveData &s = save_->data();
    s.isSick = 1;
    s.sickStartTime = t;
    s.sickCaredToday = 0;
    sickStrokes_ = 0;
    sickDay_ = 0;
    pushEvent(FairyEventType::GOT_SICK);
    save_->markDirty();
}

void Fairy::cure(uint32_t t)
{
    (void)t;
    SaveData &s = save_->data();
    bool ignored = (s.sickCaredToday == 0);
    s.isSick = 0;
    s.happiness = Cfg::POST_SICK_HAPPINESS;
    if (ignored)
    {
        uint32_t bill = (uint32_t)random(Cfg::HEALER_BILL_MIN, Cfg::HEALER_BILL_MAX + 1);
        uint32_t coins = s.coins;
        if (bill > coins)
            bill = coins; // never negative
        s.coins = coins - bill;
        pushEvent(FairyEventType::HEALER_BILL, (int16_t)bill);
    }
    else
    {
        pushEvent(FairyEventType::CURED);
    }
    if (state_ == FairyState::SICK)
        state_ = FairyState::ROAMING;
    save_->markDirty();
    save_->saveImmediate();
}

void Fairy::step(uint32_t t, uint32_t dtSec, bool live)
{
    SaveData &s = save_->data();
    int prevH = (int)s.hunger;
    int prevP = (int)s.happiness;

    // Sleep end
    if (s.isSleeping && t >= s.sleepWakeTime)
        wakeUp();

    // Sickness
    if (s.isSick)
    {
        if (t >= s.sickStartTime + Cfg::SICK_DURATION_SEC)
            cure(t);
    }
    else if (!s.isSleeping && s.happiness < Cfg::SICK_HAPPINESS_THRESHOLD)
    {
        getSick(t);
    }

    // Decay
    float hours = (float)dtSec / 3600.0f;
    float hRate = s.isSleeping ? Cfg::HUNGER_DECAY_SLEEP_PER_HOUR : Cfg::HUNGER_DECAY_PER_HOUR;
    if (t < s.wellFedUntil)
        hRate = 0; // Well-Fed buffer pauses decay
    s.hunger = clampf(s.hunger - hRate * hours, 0, 100);

    float pRate = Cfg::HAPPY_DECAY_PER_HOUR;
    if (s.hunger < Cfg::LOW_HUNGER_THRESHOLD)
        pRate += Cfg::HAPPY_EXTRA_LOW_HUNGER_PER_HOUR;
    if (s.hasPoop)
        pRate += Cfg::HAPPY_EXTRA_POOP_PER_HOUR;
    s.happiness = clampf(s.happiness - pRate * hours, 0, 100);

    // Poop cycle
    if (!s.hasPoop && !s.isSleeping && s.nextPoopTime != 0 && t >= s.nextPoopTime)
    {
        if (live)
        {
            poopPending_ = true;
        }
        else
        {
            s.hasPoop = 1;
            s.poopSpawnTime = t;
            poopX_ = Cfg::RUG_CX + (float)random(-40, 41);
            poopY_ = Cfg::RUG_CY + (float)random(-5, 25);
            scheduleNextPoop(t);
            save_->markDirty();
        }
    }
    if (s.hasPoop && t >= s.poopSpawnTime + Cfg::POOP_SELFCLEAN_SEC)
    {
        if (live)
        {
            cleaningPending_ = true;
        }
        else
        {
            s.hasPoop = 0;
            s.happiness = clampf(s.happiness - Cfg::SELFCLEAN_HAPPY_PENALTY, 0, 100);
            save_->markDirty();
        }
    }

    if ((int)s.hunger != prevH || (int)s.happiness != prevP)
        save_->markDirty();
}

// ---------------------------------------------------------------------------
// Player actions
// ---------------------------------------------------------------------------
FeedResult Fairy::feed(uint8_t itemId, uint32_t nowMs)
{
    SaveData &s = save_->data();
    if (s.isSleeping)
        return FeedResult::ASLEEP;
    const ItemDef *def = ItemRegistry::get(itemId);
    if (!def || itemId >= FOOD_SLOTS || s.foodCount[itemId] == 0)
        return FeedResult::NO_STOCK;
    if (s.hunger >= 99.5f)
        return FeedResult::FULL;

    s.foodCount[itemId]--;
    s.hunger = clampf(s.hunger + (float)def->hungerRestore, 0, 100);

    uint32_t now = time_->nowUnix();
    uint32_t base = s.wellFedUntil > now ? s.wellFedUntil : now;
    uint32_t until = base + (uint32_t)def->wellFedMinutes * 60UL;
    if (until > now + Cfg::WELL_FED_CAP_SEC)
        until = now + Cfg::WELL_FED_CAP_SEC;
    s.wellFedUntil = until;

    beginState(FairyState::EATING, nowMs, Cfg::EAT_MS);
    save_->markDirty();
    save_->saveImmediate(); // milestone action
    return FeedResult::OK;
}

void Fairy::pet(uint32_t nowMs)
{
    SaveData &s = save_->data();
    if (s.isSleeping)
        return;
    s.happiness = clampf(s.happiness + Cfg::PET_HAPPY_PER_STROKE, 0, 100);
    save_->markDirty();

    if (s.isSick && s.hunger >= Cfg::SICK_CARE_HUNGER_MIN && time_->hasReference())
    {
        uint32_t day = (time_->nowUnix() - s.sickStartTime) / 86400UL;
        if (day < 2)
        {
            if (day != sickDay_)
            {
                sickDay_ = (uint8_t)day;
                sickStrokes_ = 0;
            }
            if (++sickStrokes_ >= Cfg::SICK_CARE_STROKES_PER_DAY)
                s.sickCaredToday |= (uint8_t)(1U << day);
        }
    }

    if (state_ != FairyState::SICK && state_ != FairyState::EATING && state_ != FairyState::POOPING &&
        state_ != FairyState::CLEANING)
    {
        beginState(FairyState::BEING_PET, nowMs, Cfg::BEING_PET_MS);
    }
    else if (state_ == FairyState::BEING_PET)
    {
        stateUntilMs_ = nowMs + Cfg::BEING_PET_MS;
    }
}

bool Fairy::cleanPoop()
{
    SaveData &s = save_->data();
    if (!s.hasPoop)
        return false;
    s.hasPoop = 0;
    s.happiness = clampf(s.happiness + (float)random(Cfg::CLEAN_HAPPY_BONUS_MIN, Cfg::CLEAN_HAPPY_BONUS_MAX + 1), 0, 100);
    cleaningPending_ = false;
    save_->markDirty();
    return true;
}

bool Fairy::startSleep()
{
    SaveData &s = save_->data();
    if (s.isSleeping || !time_->hasReference())
        return false;
    s.isSleeping = 1;
    s.sleepWakeTime = time_->nowUnix() + Cfg::SLEEP_DURATION_SEC;
    state_ = FairyState::SLEEPING;
    save_->markDirty();
    save_->saveImmediate();
    return true;
}

// ---------------------------------------------------------------------------
// Idle AI + motion
// ---------------------------------------------------------------------------
void Fairy::update(uint32_t nowMs, uint32_t dtMs)
{
    secAccumMs_ += dtMs;
    if (secAccumMs_ >= 1000)
    {
        secAccumMs_ -= 1000;
        tickTime();
    }
    updateAI(nowMs);
    updateMotion(nowMs, (float)dtMs / 1000.0f);
}

void Fairy::beginState(FairyState s, uint32_t nowMs, uint32_t durationMs)
{
    state_ = s;
    stateUntilMs_ = nowMs + durationMs;
}

void Fairy::finishTimedState(uint32_t nowMs)
{
    SaveData &s = save_->data();
    if (state_ == FairyState::POOPING)
    {
        s.hasPoop = 1;
        s.poopSpawnTime = time_->nowUnix();
        poopX_ = clampf(x_, Cfg::ROAM_X0, Cfg::ROAM_X1);
        poopY_ = clampf(y_ + 30, Cfg::ROAM_Y0, Cfg::ROAM_Y1 + 30);
        scheduleNextPoop(s.poopSpawnTime);
        poopPending_ = false;
        save_->markDirty();
    }
    else if (state_ == FairyState::CLEANING)
    {
        if (s.hasPoop)
        {
            s.hasPoop = 0;
            s.happiness = clampf(s.happiness - Cfg::SELFCLEAN_HAPPY_PENALTY, 0, 100);
            save_->markDirty();
        }
        cleaningPending_ = false;
    }
    state_ = FairyState::ROAMING;
    nextAiMs_ = nowMs + (state_ == FairyState::ROAMING ? 2500 : 0);
    nextWaypointMs_ = nowMs;
}

void Fairy::updateAI(uint32_t nowMs)
{
    SaveData &s = save_->data();

    // Priority overrides
    if (s.isSleeping)
    {
        state_ = FairyState::SLEEPING;
        return;
    }
    if (state_ == FairyState::SLEEPING)
        state_ = FairyState::ROAMING;
    if (s.isSick)
    {
        state_ = FairyState::SICK;
        return;
    }
    if (state_ == FairyState::SICK)
        state_ = FairyState::ROAMING;

    // Timed actions
    if (state_ == FairyState::EATING || state_ == FairyState::BEING_PET ||
        state_ == FairyState::POOPING || state_ == FairyState::CLEANING)
    {
        if ((int32_t)(nowMs - stateUntilMs_) >= 0)
            finishTimedState(nowMs);
        return;
    }

    if (poopPending_ && !s.hasPoop)
    {
        beginState(FairyState::POOPING, nowMs, Cfg::POOPING_MS);
        return;
    }
    if (cleaningPending_ && s.hasPoop)
    {
        beginState(FairyState::CLEANING, nowMs, Cfg::CLEANING_MS);
        return;
    }

    if ((int32_t)(nowMs - nextAiMs_) >= 0)
        chooseActivity(nowMs);
}

void Fairy::chooseActivity(uint32_t nowMs)
{
    float h = save_->data().happiness;
    FairyState st[5];
    uint16_t w[5];
    uint8_t n = 0;
    auto add = [&](FairyState s, uint16_t weight) {
        st[n] = s;
        w[n] = weight;
        n++;
    };
    add(FairyState::ROAMING, 30);
    add(FairyState::DANCING, h > 70.0f ? 45 : 12);
    add(FairyState::TALKING_ON_PHONE, 12);
    if (hasActivePet())
        add(FairyState::PLAYING_WITH_PET, 22);
    add(FairyState::POUTING, (h >= 20.0f && h <= 45.0f) ? 40 : 4);

    uint32_t total = 0;
    for (uint8_t i = 0; i < n; i++)
        total += w[i];
    uint32_t r = (uint32_t)random(0, (long)total);
    uint8_t pick = 0;
    for (uint8_t i = 0; i < n; i++)
    {
        if (r < w[i])
        {
            pick = i;
            break;
        }
        r -= w[i];
    }
    state_ = st[pick];
    nextAiMs_ = nowMs + (uint32_t)random((long)Cfg::AI_MIN_MS, (long)Cfg::AI_MAX_MS + 1);
    nextWaypointMs_ = nowMs;
}

void Fairy::pickWaypoint(uint32_t nowMs)
{
    targetX_ = rndRange(Cfg::ROAM_X0, Cfg::ROAM_X1);
    targetY_ = rndRange(Cfg::ROAM_Y0, Cfg::ROAM_Y1);
    nextWaypointMs_ = nowMs + (uint32_t)random(3500, 7000);
}

void Fairy::updateMotion(uint32_t nowMs, float dtSec)
{
    SaveData &s = save_->data();

    if (state_ == FairyState::SLEEPING || state_ == FairyState::SICK)
    {
        x_ = Cfg::RUG_CX;
        y_ = Cfg::RUG_CY - 12;
    }
    else if (state_ == FairyState::ROAMING || state_ == FairyState::PLAYING_WITH_PET)
    {
        if ((int32_t)(nowMs - nextWaypointMs_) >= 0)
            pickWaypoint(nowMs);
        float dx = targetX_ - x_, dy = targetY_ - y_;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > 1.5f)
        {
            float stepLen = Cfg::FAIRY_SPEED_PX_S * dtSec;
            if (stepLen > dist)
                stepLen = dist;
            x_ += dx / dist * stepLen;
            y_ += dy / dist * stepLen;
            if (fabsf(dx) > 2.0f)
                facingRight_ = dx > 0;
        }
    }

    // Pet companion follows (or orbits while playing)
    if (s.activePetId != NO_ACTIVE_PET)
    {
        float tx, ty;
        if (state_ == FairyState::PLAYING_WITH_PET)
        {
            float a = (float)nowMs / 600.0f;
            tx = x_ + cosf(a) * 42.0f;
            ty = y_ + 20.0f + sinf(a) * 18.0f;
        }
        else
        {
            tx = x_ + (facingRight_ ? -36.0f : 36.0f);
            ty = y_ + 24.0f;
        }
        float k = clampf(dtSec * 3.0f, 0, 1);
        petX_ += (tx - petX_) * k;
        petY_ += (ty - petY_) * k;
    }
}
