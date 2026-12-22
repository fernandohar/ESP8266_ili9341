#include "../src/ForestRun.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using Run = ForestRun;

static int steer(const Run &r) {
  // Let the next landing come into view. Leave extra room before a timed branch.
  if (r.standing < 0) return 0;
  int waitUntil = r.path[r.last].kind == Run::Moss ? 150 : 182;
  if (r.feet - r.camera > waitUntil) return 0;
  return r.path[r.last+1].x > r.path[r.last].x ? 1 : -1;
}

static void checkRoute(bool hard, int seed) {
  Run r;
  r.start(hard, seed);
  int stumps = 0;
  for (int i = 0; i < 2500; ++i) {
    int prev = r.last;
    auto e = r.step(steer(r));
    if (e == Run::Escaped) break;
    assert(e != Run::Missed);
    if (prev != r.last) {
      assert(r.last == prev + 1);
      const auto &b = r.path[r.last];
      if (b.kind == Run::Stump) {
        ++stumps;
        int crossing = b.blockRight ? r.x - b.x : b.x + Run::width - r.x;
        assert(crossing >= 75);
        assert(steer(r) == 0 || steer(r) == (b.blockRight ? -1 : 1));
        // Trying the near exit pins Mei against the stump.
        Run blocked = r;
        for (int t = 0; t < 6; t++) blocked.step(b.blockRight ? 1 : -1);
        assert(blocked.standing == r.last);
        assert(blocked.x == (b.blockRight ? b.right() : b.left()));
      }
    }
  }
  assert(r.last == r.total && r.lives == 3);
  assert(stumps == (hard ? 7 : 0));
}

int main() {
  for (int mode : {0,1}) {
    for (int seed = 0; seed < 1000; seed++) checkRoute(mode, seed);
    Run r;
    r.start(mode, 0);
    for (int n = 3; n > 0; n--) {
      r.respawn();
      assert(r.feet - r.camera + Run::gap + 20 <= 320);
      for (int i = 0; i < 71; i++) assert(r.step(0) != Run::Missed);
      assert(r.step(0) == Run::Missed && r.lives == n - 1);
    }
  }
  for (int dir : {-1,1}) {
    Run m;
    m.start(true,0);
    m.last = 1;
    m.respawn();
    for (int i = 0; i < 5; ++i) m.step(dir);
    assert(m.vx * dir == 6);
    Run coast = m;
    for (int i = 0; i < 8; ++i) {
      m.step(-dir);
      assert(m.vx * dir > 0);
    }
    m.step(-dir);
    assert(m.vx * dir < 0);
    int start = coast.x;
    for (int i = 0; i < 12; ++i) coast.step(0);
    assert((coast.x - start) * dir >= 39);
  }
  Run r;
  r.start(true,1);
  r.last = 2;
  r.respawn();
  for (int i = 1; i < Run::breakTicks; i++) {
    r.step(0);
    assert(!r.path[2].broken);
  }
  assert(r.step(0) == Run::Snapped && r.path[2].broken && r.standing == -1);
  r.respawn();
  assert(!r.path[2].broken && r.standing == 2);
  r.start(false,0);
  r.camera = -318;
  r.standing = -1;
  r.vy = 6;
  assert(r.step(0) == Run::Missed && r.lives == 2);
  r.start(true,0);
  r.last = 2;
  r.respawn();
  assert(r.step(0) == Run::PickedUp);
  r.respawn();
  r.step(0);
  assert(r.nuts == 1);
  puts("2000 routes, 7000 detours, opening time, moss braking, breaking, pickups and retries passed");
}
