// c++ -std=c++11 tools/check_home_chorus.cpp -o /tmp/check_themes
#include "../src/GameMusic.h"
#include <cassert>
#include <cstdio>
using namespace GameMusic;
int main() {
  const int games[] = {SCENE_ACORN_CATCH, SCENE_TIC_TAC_TOE, SCENE_WHACK_A_MOLE,
    SCENE_CAT_BUS_CROSS, SCENE_SLIDE_PUZZLE, SCENE_CONNECT_FOUR, SCENE_FOREST_DESCENT};
  Player p;
  for (int game : games) {
    Theme t = lookup(game);
    assert(t.count && t.notes[0].hz);
    uint32_t now = 0xfffffff0u;
    const int card = game | previewBit;
    assert(!p.tick(now, card, true, false));
    assert(!p.tick(now+599, card, true, false));
    assert(p.tick(now+600, card, true, false) == (t.notes[0].hz+1)/2);
    assert(!p.tick(now+600+t.previewMs, card, true, false));
    assert(!p.tick(now+600+t.previewMs+30000, card, true, false));
    uint32_t start = now;
    for (unsigned i=0;i<t.count;i++) {
      Note n = t.notes[i];
      assert(n.ms && (!n.hz || n.ms >= 12));
      assert(p.tick(now, game, true, true) == n.hz);
      assert(!p.tick(now+n.ms-1, game, true, true));
      now += n.ms;
    }
    if (game == SCENE_CAT_BUS_CROSS) assert(now-start == 35520);
    assert(!p.tick(now+599, game, true, true));
    assert(p.tick(now+600, game, true, true) == t.notes[0].hz);
    assert(!p.tick(now+620, game, false, true));
    assert(p.tick(now+5620, game, true, true) == t.notes[0].hz);
    assert(!p.tick(now+5621, SCENE_PET_TOTORO, true, true));
    assert(!p.tick(now+5622, SCENE_SETTINGS, true, true));
  }
  assert(!p.tick(0, SCENE_ACORN_CATCH | previewBit,true,true));
  assert(!p.tick(510, SCENE_TIC_TAC_TOE | previewBit,true,true));
  assert(!p.tick(610, SCENE_TIC_TAC_TOE | previewBit,true,true));
  assert(!p.tick(1100,0,true,true));
  // Leaving a musical game for Traffic Race must stop the melody.
  assert(p.tick(1200, SCENE_ACORN_CATCH, true, true));
  assert(!p.tick(1300, SCENE_TRAFFIC_RACE | previewBit, true, true));
  assert(!p.tick(2000, SCENE_TRAFFIC_RACE | previewBit, true, true));
  assert(!p.tick(2400, SCENE_TRAFFIC_RACE, true, true));
  assert(!lookup(SCENE_TRAFFIC_RACE).count);
  puts("Seven themes, previews, loop, priority, pitch, silence and rollover passed");
}
