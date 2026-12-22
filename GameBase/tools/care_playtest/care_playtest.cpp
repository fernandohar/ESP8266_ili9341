// Replays a few kinds of player against the real care simulation (PetSim.cpp and
// PetTotoroState.cpp) to check how the pacing feels, minute by minute.
//
//   g++ -std=c++11 -O1 -I tools/care_playtest -I src -o /tmp/care_playtest
//     tools/care_playtest/care_playtest.cpp src/PetSim.cpp src/PetTotoroState.cpp
//   /tmp/care_playtest            # summary of every persona
//   /tmp/care_playtest desk -v    # one persona with a per-minute timeline
//
// Run from GameBase/. Scene-side amounts (petting, game rewards, food) are copied
// from Scene_PetTotoro.h / GroceryFoods.h below; keep them in step.

#include <string.h>

#include "GroceryFoods.h"
#include "PetSim.h"
#include "PetTotoroState.h"

// From Scene_PetTotoro.h.
static const int PET_HAPPINESS = 6;          // PET_PET_HAPPINESS
static const int PETS_PER_MINUTE = 3;        // PET_PET_MAX_SESSION per PET_PET_COOLDOWN_MS
static const int HUNGRY_POSE = 30;           // PET_HUNGRY_POSE_THRESHOLD
static const int WIN_HAPPINESS = 12;         // GAME_WIN_HAPPINESS
static const int LOSS_HAPPINESS = 4;         // GAME_LOSS_HAPPINESS
// Typical mini-game: about 3 minutes, won a bit over half the time, ~15 coins.
static const int GAME_MINUTES = 3;
static const int WIN_COINS = 15;

static int face(int happiness) {  // mirrors moodEye(): 4 = happiest .. 0 = sad
  if (happiness >= 80) return 4;
  if (happiness >= 60) return 3;
  if (happiness >= 40) return 2;
  if (happiness >= 20) return 1;
  return 0;
}
static const char *FACE_NAME[] = {"sad", "normal", "content", "excited", "happiest"};

struct Run {
  int minute = 0;
  bool inRoom = false;      // meadow on screen (soot only spawns there)
  bool playing = false;     // someone is holding the console
  int coins = 0;
  int soot = 0;
  long nextSootMin = 0;
  long mealSootMin = -1;
  bool verbose = false;
  unsigned rng = 12345;

  // what the player saw
  int playMinutes = 0, baths = 0, sootSeen = 0, sootCleaned = 0, meals = 0, games = 0, pats = 0;
  int faceChangesWhilePlaying = 0, lastFace = -1;
  int hungryMinutes = 0, hungrySeen = 0, sickMinutes = 0, cappedPlayMinutes = 0;
  int hungryButBroke = 0;
  int firstHungry = -1, firstSick = -1, firstZero = -1;

  int rand(int lo, int hi) {  // inclusive
    rng = rng * 1103515245u + 12345u;
    return lo + (int)((rng >> 16) % (unsigned)(hi - lo + 1));
  }

  void scheduleSoot() {
    nextSootMin = minute + rand(PET_SOOT_SPAWN_MIN_MS / 60000, PET_SOOT_SPAWN_MAX_MS / 60000);
  }

  void spawnSoot() {
    if (soot >= PET_SOOT_MAX_ON_GROUND) return;
    soot++;
    PetTotoroState::adjustCleanness(-PET_STAT_PER_PIP);
    if (playing) sootSeen++;
  }

  // One minute of powered-on time.
  void tick() {
    PetSim::statusUpdateTick();
    minute++;
    if (inRoom) {
      if (minute >= nextSootMin) {
        spawnSoot();
        scheduleSoot();
      }
      if (mealSootMin >= 0 && minute >= mealSootMin) {
        spawnSoot();
        mealSootMin = -1;
      }
    }
    const PetTotoroStats &s = PetTotoroState::stats();
    if (s.hunger < HUNGRY_POSE) {
      hungryMinutes++;
      if (playing) hungrySeen++;
      if (firstHungry < 0) firstHungry = minute;
    }
    if (PetTotoroState::isSick()) {
      sickMinutes++;
      if (firstSick < 0) firstSick = minute;
    }
    if (s.happiness <= 0 && firstZero < 0) firstZero = minute;
    if (playing) {
      playMinutes++;
      if (s.happiness >= PET_STAT_MAX) cappedPlayMinutes++;
      int f = face(s.happiness);
      if (lastFace >= 0 && f != lastFace) faceChangesWhilePlaying++;
      lastFace = f;
    }
    if (verbose) {
      printf("%4d:%02d  hunger %3d  happy %3d (%-8s) clean %3d  soot %d  coins %3d  %s\n",
             minute / 60, minute % 60, s.hunger, s.happiness, FACE_NAME[face(s.happiness)],
             s.cleanness, soot, coins, playing ? (inRoom ? "[room]" : "[game]") : "");
    }
  }

  void idle(int minutes) {
    for (int i = 0; i < minutes; i++) tick();
  }

  // --- what a person does ----------------------------------------------------
  void enterRoom() {
    if (!inRoom && nextSootMin <= minute) scheduleSoot();
    inRoom = true;
  }

  void pat(int times) {
    for (int i = 0; i < times; i++) {
      PetTotoroState::adjustHappiness(PET_HAPPINESS);
      PetTotoroState::recordPetting();
      pats++;
      if ((i + 1) % PETS_PER_MINUTE == 0) tick();
    }
  }

  void clean() {
    if (PetTotoroState::stats().cleanness < 30) {  // Bathe from the menu
      PetTotoroState::setCleanness(PET_STAT_MAX);
      PetTotoroState::addCareXP(5);
      baths++;
      tick();
    }
    while (soot > 0) {
      soot--;
      sootCleaned++;
      PetTotoroState::adjustCleanness(PET_STAT_PER_PIP);
      PetTotoroState::addCareXP(10);
    }
  }

  // Buys the most filling food they can afford, like a kid would.
  bool feed() {
    int best = -1;
    for (int i = 0; i < GROCERY_FOOD_COUNT; i++) {
      const GroceryFood &f = groceryFood(i);
      if (f.cost <= coins && (best < 0 || f.hunger > groceryFood(best).hunger)) best = i;
    }
    if (PetTotoroState::stats().hunger < HUNGRY_POSE && (best < 0 || groceryFood(best).hunger < 10)) {
      hungryButBroke++;
    }
    if (best < 0) return false;
    const GroceryFood &f = groceryFood(best);
    coins -= f.cost;
    inRoom = false;
    tick();  // walking to the shop and back
    inRoom = true;
    PetTotoroState::adjustHunger(f.hunger);
    PetTotoroState::adjustHappiness(f.happiness);
    PetTotoroState::addCareXP(4);
    if (f.hunger >= PET_SOOT_MEAL_HUNGER) {
      mealSootMin = minute + rand(PET_SOOT_AFTER_MEAL_MIN_MS / 60000, PET_SOOT_AFTER_MEAL_MAX_MS / 60000);
    }
    meals++;
    return true;
  }

  // Shops while it looks peckish: up to two meals a visit, or one free snack.
  void feedUntilFull() {
    for (int i = 0; i < 2 && PetTotoroState::stats().hunger < 50; i++) {
      int before = coins;
      if (!feed() || before == coins) break;
    }
  }

  void playGame() {
    inRoom = false;
    idle(GAME_MINUTES);
    bool win = rand(0, 99) < 55;
    PetTotoroState::adjustHappiness(win ? WIN_HAPPINESS : LOSS_HAPPINESS);
    PetTotoroState::adjustHunger(-PET_GAME_PLAY_HUNGER_COST);
    PetTotoroState::adjustCleanness(-PET_GAME_PLAY_CLEAN_COST);
    PetTotoroState::addCareXP(win ? 8 : 3);
    if (win) coins += WIN_COINS;
    games++;
    enterRoom();
  }

  // A short visit: pat, tidy, feed if it looks hungry, maybe a game or two.
  void visit(int gamesToPlay, int minutes) {
    playing = true;
    enterRoom();
    int start = minute;
    pat(3);
    clean();
    feedUntilFull();
    for (int g = 0; g < gamesToPlay; g++) {
      feedUntilFull();
      playGame();
      clean();
      if (PetTotoroState::stats().happiness < 90) pat(3);
    }
    feedUntilFull();
    while (minute - start < minutes) {
      tick();
      clean();
    }
    playing = false;
    lastFace = -1;
  }

  void summary(const char *name) {
    const PetTotoroStats &s = PetTotoroState::stats();
    printf("%-10s %5.1f h powered, %3d min played | games %2d meals %2d pats %3d | soot seen %2d"
           " baths %d | face changes while playing %2d | hungry %3d min (%2d while playing), sick %3d min | capped at 100 %2d%%"
           " | hungry & broke %d | end: hunger %d happy %d clean %d coins %d stage %d\n",
           name, minute / 60.0, playMinutes, games, meals, pats, sootSeen, baths,
           faceChangesWhilePlaying, hungryMinutes, hungrySeen, sickMinutes,
           playMinutes ? cappedPlayMinutes * 100 / playMinutes : 0, hungryButBroke,
           s.hunger, s.happiness, s.cleanness, coins, PetTotoroState::stage());
  }
};

// Kid after school: three 25-minute sessions a day for three days, console off in
// between (no RTC, so the pet is frozen while off).
static void kid(Run &r) {
  for (int day = 0; day < 3; day++)
    for (int s = 0; s < 3; s++) r.visit(4, 25);
}

// Console left on the desk for 8 h; a 5-minute check-in with one quick game
// every 45 min.
static void desk(Run &r) {
  r.visit(2, 15);
  for (int i = 0; r.minute < 8 * 60; i++) {
    r.idle(45);
    r.visit(1, 5);
  }
}

// Busy adult: left on 8 h, looks at it every 2.5 h and plays a few games.
static void busy(Run &r) {
  r.visit(2, 15);
  while (r.minute < 8 * 60) {
    r.idle(150);
    r.visit(3, 12);
  }
}

// Plays once and forgets the console is on.
static void forgot(Run &r) {
  r.visit(2, 15);
  r.inRoom = true;
  r.idle(16 * 60);
}

int main(int argc, char **argv) {
  struct { const char *name; void (*fn)(Run &); } personas[] = {
      {"kid", kid}, {"desk", desk}, {"busy", busy}, {"forgot", forgot}};
  const char *only = argc > 1 ? argv[1] : NULL;
  bool verbose = argc > 2 && strcmp(argv[2], "-v") == 0;
  for (auto &p : personas) {
    if (only && strcmp(only, p.name) != 0) continue;
    PetTotoroState::reset();
    Run r;
    r.verbose = verbose;
    p.fn(r);
    r.summary(p.name);
    if (strcmp(p.name, "forgot") == 0 || verbose) {
      printf("%-10s first hungry pose at %.1f h, sick banner at %.1f h, happiness 0 at %.1f h\n", "",
             r.firstHungry / 60.0, r.firstSick / 60.0, r.firstZero / 60.0);
    }
  }
  return 0;
}
