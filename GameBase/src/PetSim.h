#ifndef _PETSIM_H_
#define _PETSIM_H_

#include <Arduino.h>

// One simulation step per minute (on-device tick or offline catch-up).
#define PET_STATUS_TICK_MS 60000

// Without a real-time clock (the default build) the pet only lives while the
// console is powered on, so these rates are tuned for play sessions of tens of
// minutes rather than for days. Check balance changes with tools/care_playtest.

// Hunger decay per minute (0..100 scale). A full baby reaches the hungry pose
// (PET_HUNGRY_POSE_THRESHOLD, 30) after ~3.3 h; an adult after ~6 h. A new pet
// starts at PET_START_HUNGER, so its first hungry pose comes after ~1.5 h.
#define PET_BABY_HUNGER_DECAY_PER_MIN 0.35f
#define PET_ADULT_HUNGER_DECAY_PER_MIN 0.2f
// Cleanness reaches 0 in ~24 h if never bathed; soot does most of the dirtying.
#define PET_CLEAN_DECAY_PER_MIN (100.0f / (24.0f * 60.0f))
// Excitement proportional decay per minute (fraction of current value).
#define PET_EXCITEMENT_DECAY_FRAC 0.015f

// Baseline happiness drift, applied every tick so care has to be repeated
// instead of banked once. It is a fraction of the square root of what is left,
// which makes the slide steepest while the pet is still happy and gentler as it
// nears the bottom (h traces a (1 - t/T)^2 curve) while, unlike a plain
// proportional decay, still reaching 0 in finite time.
//
// Calibrated so an untouched new pet (starting at PET_START_HAPPINESS) bottoms
// out after ~10 h of powered-on time, with the needs below adding to the slide.
// Escaping hangs off that same 0.
#define PET_HAPPINESS_DECAY_RATE 0.0222f

// Each unmet need (hungry, dirty, lonely) steepens that same slide by a sixth
// rather than adding a flat penalty, which near the bottom would dwarf the drift
// and straighten the curve back out.
#define PET_NEED_HAPPY_RATE (PET_HAPPINESS_DECAY_RATE / 6.0f)

// Soot (the mess Totoro leaves, swept away with the Clean menu's broom) only
// appears while the meadow is on screen: the first a few minutes after power-on,
// then one every 15-25 min, plus one Totoro drops a minute or two after any
// meal. Each soot costs a pip of cleanness, so the four that can lie around at
// once make the pet dirty and unhappy.
#define PET_SOOT_MAX_ON_GROUND 4
#define PET_SOOT_SPAWN_MIN_MS (15UL * 60000UL)
#define PET_SOOT_SPAWN_MAX_MS (25UL * 60000UL)
#define PET_SOOT_AFTER_MEAL_MIN_MS 60000UL
#define PET_SOOT_AFTER_MEAL_MAX_MS 120000UL
#define PET_SOOT_FIRST_MIN_MS (2UL * 60000UL)
#define PET_SOOT_FIRST_MAX_MS (4UL * 60000UL)

// A newly adopted pet starts part-way down, so the first meal and the first
// pats visibly lift its face instead of being swallowed by the 100 cap.
#define PET_START_HUNGER 70
#define PET_START_HAPPINESS 70

// Happiness tick thresholds (0..100 scale). The boost tops the pet up while
// every stat is high; keep it small so it counteracts the drift rather than
// snapping straight back to the PET_STAT_MAX clamp.
#define PET_HAPPINESS_BOOST 1
#define PET_HUNGRY_HAPPY_THRESHOLD 15
#define PET_DIRTY_HAPPY_THRESHOLD 10
#define PET_LONELY_PET_MINUTES 120
#define PET_ALL_GOOD_HUNGER 80
#define PET_ALL_GOOD_CLEAN 80
#define PET_ALL_GOOD_EXCITEMENT 80
#define PET_ALL_GOOD_PET_WITHIN_MIN 60

// Mini-game side effects (applied in applyGameReward).
#define PET_GAME_WIN_EXCITEMENT 5
#define PET_GAME_LOSE_EXCITEMENT 10
#define PET_GAME_CASUAL_EXCITEMENT 1   // 2P Tic-Tac-Toe (no win/lose verdict)
#define PET_GAME_PLAY_HUNGER_COST 3
#define PET_GAME_PLAY_CLEAN_COST 6

// Totoro leaves once happiness has bottomed out and stayed there for the grace
// period; the banner warns well before that (~6.5 h into a neglect run).
#define PET_ESCAPE_HAPPINESS 0
#define PET_UNHAPPY_BANNER 15

class PetSim {
  public:
    static void statusUpdateTick();
    // Apply `seconds` of elapsed real time (offline catch-up): one tick per minute.
    static void applyElapsedSeconds(uint32_t seconds);
    // Advance the simulation off a free-running millis() clock. Called every game
    // tick from the scene manager, so minutes accrue no matter which scene is on
    // screen or whether a modal menu is open.
    static void service(unsigned long nowMs);
};

#endif
