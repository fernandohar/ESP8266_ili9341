#ifndef _SOUNDPLAYER_H_
#define _SOUNDPLAYER_H_

#include <Arduino.h>
#include "BuzzerMix.h"

#define MAX_SOUND_TONE_SIZE 200

class SoundPlayer {
  public:
    enum Option { Music = 1, Effects = 2, HighPitch = 4 };
    static bool enabled(Option option);
    static uint8_t volume(Option channel);
    static bool adjustVolume(Option channel, int delta);
    static bool togglePitch();
    static void setGameMusic(uint8_t scene, bool preview = false);
    static void begin(uint8_t speakerPin);
    static void play(const Buzzer::Cue &cue);
    static bool enqueue(int soundTone, int soundDurationMs);
#if !defined(ARDUINO_ARCH_ESP32)
    static void update();
#endif

  private:
    struct SoundNote {
      int tone;
      int durationMs;
    };

    static bool pushNote(int soundTone, int soundDurationMs);
    static bool popNote(SoundNote *note);
    static void servicePlayback();
    static bool saveOptions(uint8_t flags);
    static void startTone(int soundTone, uint8_t level);
    static void stopTone();

#if defined(ARDUINO_ARCH_ESP32)
    static void soundTask(void *param);
#endif

    static uint8_t _speakerPin;
    static int _toneQueue[MAX_SOUND_TONE_SIZE];
    static int _durationQueue[MAX_SOUND_TONE_SIZE];
    static volatile int _queueCount;
    static volatile int _queueHead;
    static volatile int _queueTail;
    static bool _playing;

    static unsigned long _stopAtMs;

#if defined(ARDUINO_ARCH_ESP32)
    static TaskHandle_t _taskHandle;
    static portMUX_TYPE _queueMux;
#endif
};

#endif
