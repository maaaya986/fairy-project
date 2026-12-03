#pragma once
#include <Arduino.h>
#include "../core/SaveManager.h"
#include "../core/TimeManager.h"

enum class FairyState : uint8_t
{
    ROAMING,
    DANCING,
    TALKING_ON_PHONE,
    PLAYING_WITH_PET,
    POUTING,
    POOPING,
    CLEANING,
    SLEEPING,
    SICK,
    EATING,
    BEING_PET
};

enum class Mood : uint8_t { HAPPY, NEUTRAL, SAD };

enum class FeedResult : uint8_t { OK, NO_STOCK, FULL, ASLEEP };

enum class FairyEventType : uint8_t { NONE, WOKE_UP, GOT_SICK, CURED, HEALER_BILL };

struct FairyEvent
{
    FairyEventType type = FairyEventType::NONE;
    int16_t value = 0; // e.g. healer bill amount
};

// Game logic only - no drawing in here.
class Fairy
{
public:
    void begin(SaveManager *save, TimeManager *time, uint32_t nowMs);
    void update(uint32_t nowMs, uint32_t dtMs);

    // Actions
    FeedResult feed(uint8_t itemId, uint32_t nowMs);
    void pet(uint32_t nowMs); // one "stroke" worth of rubbing
    bool cleanPoop();
    bool startSleep();

    // Queries
    FairyState state() const { return state_; }
    Mood mood() const;
    float hunger() const { return save_->data().hunger; }
    float happiness() const { return save_->data().happiness; }
    bool isSleeping() const { return save_->data().isSleeping != 0; }
    bool isSick() const { return save_->data().isSick != 0; }
    bool hasPoop() const { return save_->data().hasPoop != 0; }
    bool isWellFed() const;
    bool hasActivePet() const { return save_->data().activePetId != NO_ACTIVE_PET; }
    float x() const { return x_; }
    float y() const { return y_; }
    bool facingRight() const { return facingRight_; }
    float poopX() const { return poopX_; }
    float poopY() const { return poopY_; }
    float petX() const { return petX_; }
    float petY() const { return petY_; }
    static const char *stateName(FairyState s);

    bool pollEvent(FairyEvent &out);

private:
    void tickTime();
    void step(uint32_t t, uint32_t dtSec, bool live);
    void wakeUp();
    void getSick(uint32_t t);
    void cure(uint32_t t);
    void scheduleNextPoop(uint32_t t);
    void pushEvent(FairyEventType type, int16_t value = 0);

    void updateAI(uint32_t nowMs);
    void updateMotion(uint32_t nowMs, float dtSec);
    void beginState(FairyState s, uint32_t nowMs, uint32_t durationMs);
    void chooseActivity(uint32_t nowMs);
    void pickWaypoint(uint32_t nowMs);
    void finishTimedState(uint32_t nowMs);

    SaveManager *save_ = nullptr;
    TimeManager *time_ = nullptr;

    // Time bookkeeping
    uint32_t lastProcessedUnix_ = 0;
    uint32_t secAccumMs_ = 0;

    // Sickness care tracking (RAM only)
    uint8_t sickStrokes_ = 0;
    uint8_t sickDay_ = 0;

    // Live-only requests raised by step()
    bool poopPending_ = false;
    bool cleaningPending_ = false;

    // AI / motion
    FairyState state_ = FairyState::ROAMING;
    uint32_t stateUntilMs_ = 0;
    uint32_t nextAiMs_ = 0;
    uint32_t nextWaypointMs_ = 0;
    float x_ = 160, y_ = 330;
    float targetX_ = 160, targetY_ = 330;
    bool facingRight_ = true;
    float petX_ = 190, petY_ = 340;
    float poopX_ = 160, poopY_ = 380;

    // Event queue
    FairyEvent events_[4];
    uint8_t eventCount_ = 0;
};
