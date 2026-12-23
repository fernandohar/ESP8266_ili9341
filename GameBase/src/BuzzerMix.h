#pragma once
#include <stdint.h>

namespace Buzzer {
// Hand-arranged pitch curves from the supplied clips. Hz, ms. Noise and
// chords become short stepped gestures. No MP3 decoder or samples in flash.
struct Step { uint16_t hz, ms; };
struct Cue { const Step *steps; unsigned count; uint8_t priority; };
#define CUE(name, priority, ...) static constexpr Step name##Notes[] = {__VA_ARGS__}; \
  static constexpr Cue name = {name##Notes, sizeof(name##Notes)/sizeof(Step), priority}
CUE(Select,1,{1320,32},{1980,42}); // 634748
CUE(Coin,2,{1000,81},{1490,90}); // 584191
CUE(Bonus,2,{800,24},{1060,23},{1340,25},{1590,32},{2010,36},{2290,42}); // 634754
CUE(Hop,1,{270,16},{312,16},{360,16},{420,16},{490,16},{570,16},{660,16},{790,16}); // 531048
CUE(Jump,1,{450,20},{520,20},{590,20},{660,20},{730,20},{800,20},{870,20},{940,20},
    {1010,20},{1080,20},{1150,20},{1220,20},{1290,12}); // 171817
CUE(Error,1,{349,62},{0,15},{247,99}); // 634755
CUE(Hurt,2,{660,22},{690,18},{567,20},{622,18},{513,22},{546,17},{453,20},{490,19},{385,23},{400,22}); // 634753
CUE(Shield,2,{264,25},{348,25},{574,25},{303,25},{478,25},{667,25},{441,25},{551,25},
    {841,25},{694,25},{983,25},{802,25},{1230,25},{1008,25},{1439,25},{1786,60}); // 634760
CUE(Crash,2,{401,14},{230,13},{955,9},{301,11},{684,10},{202,13},{440,14},{260,17},{187,29}); // 340456
CUE(LifeLost,3,{1050,42},{990,40},{830,38},{880,38},{780,40},{660,40},{697,40},{590,40},
    {525,40},{553,40},{468,42},{436,42},{370,40},{349,40},{294,45},{262,80}); // 634767
CUE(LevelUp,3,{520,38},{589,36},{670,35},{765,35},{1046,70},{1318,67},{1568,142}); // 326133
CUE(Win,4,{523,80},{659,80},{784,80},{1047,80},{1319,300}); // 584217
CUE(Over,4,{1047,200},{0,45},{784,200},{0,45},{622,200},{0,45},{523,620}); // 634762
#undef CUE

struct Voice {
  uint16_t hz;
  uint8_t level;
};
class Mixer {
  uint32_t melody = 0, effect = 0;
  static unsigned pulse(Voice v, uint32_t &phase, bool duck) {
    if (!v.hz || !v.level) { phase = 0; return 0; }
    phase = (phase + v.hz) % 32000;
    // Pulse width per 32-bit frame. Reserve headroom for the second voice.
    const unsigned width[] = {0, 4, 12, 32};
    return phase < 16000 ? (duck ? width[v.level]/4 : width[v.level]) : 0;
  }
 public:
  uint32_t frame(Voice m, Voice f) {
    unsigned a = pulse(m, melody, f.hz && f.level);
    unsigned b = pulse(f, effect, false);
    if (m.hz && m.level) b -= b/4;
    unsigned width = a+b;
    return width ? 0xffffffffu << (32-width) : 0;
  }
};
}
