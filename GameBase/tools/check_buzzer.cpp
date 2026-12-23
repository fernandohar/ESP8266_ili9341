// c++ -std=c++11 tools/check_buzzer.cpp -o /tmp/check_buzzer
#include "../src/BuzzerMix.h"
#include <cassert>
#include <cstdio>
using namespace Buzzer;
int main() {
  for (unsigned m=0; m<=3; m++) for (unsigned f=0; f<=3; f++) {
    Mixer mixer;
    unsigned last=0, changes=0;
    const unsigned width[]={0,4,12,32};
    for (unsigned i=0;i<32000;i++) {
      unsigned a = m && (400*(i+1))%32000 < 16000 ? width[m] : 0;
      unsigned b = f && (1000*(i+1))%32000 < 16000 ? width[f] : 0;
      unsigned expected = (f ? a/4 : a) + (m ? 3*b/4 : b);
      uint32_t word=mixer.frame({400,uint8_t(m)},{1000,uint8_t(f)});
      assert(unsigned(__builtin_popcount(word)) == expected);
      changes += word != last;
      last=word;
    }
    assert(changes || !(m || f));
    assert(mixer.frame({0,3},{0,3}) == 0);
  }
  puts("Mixer passed all 16 volume combinations and silence");
}
