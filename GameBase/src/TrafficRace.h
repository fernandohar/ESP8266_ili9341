#pragma once
#include <stdint.h>

struct TrafficRace {
  enum Phase { Ready, Green, Yellow, Red, Done };
  enum Result { Running, Won, Caught, Beaten, Timeout };
  static constexpr int distance = 56;
  struct Pace {
    uint16_t greenMin, greenMax, yellowMs, redMin, redMax, graceMs;
    uint16_t stride[2], mistakePct[2];
  };
  int roundNumber = 1, wins = 0;
  bool matchOver() const { return phase == Done && roundNumber == 3; }
  const Pace &pace() const {
    static constexpr Pace levels[] = {
      {1300,2200,400,650,1200,250,{250,200},{4,12}},
      { 850,1550,300,500, 950,200,{200,150},{2, 6}},
      { 500,1050,200,400, 750,150,{150,125},{1, 3}}
    };
    return levels[roundNumber-1];
  }

  Phase phase = Ready;
  Result result = Running;
  uint32_t start = 0, changed = 0, duration = 0;
  uint32_t lastStep[2] = {};
  int steps[3] = {}; // blue, player, white
  bool out[3] = {};
  int lastSide = 0;
  bool judged = false;

  bool canRun() const { return phase == Green || phase == Yellow; }

  void begin(uint32_t now) {
    const bool advance = phase == Done && !matchOver();
    const int nextRound = advance ? roundNumber + 1 : 1;
    const int priorWins = advance ? wins : 0;
    *this = TrafficRace();
    roundNumber = nextRound;
    wins = priorWins;
    start = changed = now;
    phase = Green;
    duration = random(pace().greenMin, pace().greenMax+1);
    lastStep[0] = lastStep[1] = now;
  }

  void finish(Result verdict, uint32_t now) {
    if (verdict == Won) ++wins;
    result = verdict;
    phase = Done;
    changed = now;
  }

  void tick(uint32_t now, bool left, bool right, bool held) {
    if (phase == Ready || phase == Done) return;
    if (now-start >= 45000) return finish(Timeout,now);
    if (now-changed >= duration) {
      changed = now;
      if (phase == Green) {
        phase = Yellow;
        duration = pace().yellowMs;
      } else if (phase == Yellow) {
        phase = Red;
        duration = random(pace().redMin,pace().redMax+1);
        judged = false;
      } else {
        phase = Green;
        duration = random(pace().greenMin,pace().greenMax+1);
        lastStep[0] = lastStep[1] = now;
      }
    }
    if (phase == Red && now-changed >= pace().graceMs) {
      if (!judged) {
        // White runs faster but is more likely to miss a stop.
        if (random(100)<pace().mistakePct[0]) out[0] = true;
        if (random(100)<pace().mistakePct[1]) out[2] = true;
        judged = true;
      }
      if (held || left || right) {
        out[1] = true;
        finish(Caught,now);
      }
    }
    if (!canRun()) return;
    int side = int(right)-int(left);
    if (side && side != lastSide) {
      lastSide = side;
      if (++steps[1] == distance) return finish(Won,now);
    }
    for (int cpu=0; cpu<2; ++cpu) {
      int lane = cpu*2;
      // Carry partial ticks so a 125 ms stride alternates 150 and 100 ms.
      uint32_t stride = pace().stride[cpu];
      if (out[lane] || now-lastStep[cpu] < stride) continue;
      lastStep[cpu] += stride;
      if (++steps[lane] == distance) return finish(Beaten,now);
    }
  }
};
