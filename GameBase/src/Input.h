#ifndef _INPUT_H_
#define _INPUT_H_

#include <Arduino.h>
#include "Board.h"

// Physical buttons below the screen (active LOW; Rev A uses external 100 kΩ pull-ups).
struct GameInput {
  bool left = false;
  bool right = false;
  bool home = false;
#if defined(TOTORO_REV_A)
  bool mode = false;
#endif
  bool leftPressed = false;
  bool rightPressed = false;
  bool homePressed = false;
#if defined(TOTORO_REV_A)
  bool modePressed = false;
#endif
};

class Input {
  public:
    static void begin();
    static void update();
    static void syncEdges();
    static const GameInput &current();
};

#endif
