#include "SoundPlayer.h"
#include "GameMusic.h"
#include "BuzzerOutput.h"
#include <atomic>

#if defined(ARDUINO_ARCH_ESP32)
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// The ESP32 core's tone()/noTone() forward every note to their own task, which
// starts a note with ledcAttachPin() -> ledc_get_duty(). That reads back a
// channel nothing has configured yet, so the IDF driver logs
// "ledc_get_duty(745): LEDC is not initialized" on the serial port. Claiming one
// channel here and configuring it in begin() means the peripheral is always
// initialised before a duty is read or written, and drops a task + queue hop per
// note.
static const uint8_t SOUND_LEDC_CHANNEL = 0;
static const uint8_t SOUND_LEDC_BITS = 10;
static const uint32_t SOUND_LEDC_IDLE_FREQ = 1000;
#endif

namespace {
constexpr uint8_t defaults = SoundPlayer::Music | SoundPlayer::Effects;
std::atomic<uint32_t> options{defaults};
std::atomic<uint8_t> musicRequest{0};
GameMusic::Player music;
std::atomic<uint8_t> preview{0};
std::atomic<const Buzzer::Cue *> pending{nullptr};
const Buzzer::Cue *active = nullptr;
unsigned step = 0;
uint8_t playingChannel = SoundPlayer::Effects;
uint16_t effectHz = 0;
Buzzer::Voice melody{}, fx{};
bool mixed = false;

// Preserve existing enable/pitch bits. Zero attenuation means the old full volume.
unsigned shiftFor(SoundPlayer::Option channel) {
  return channel == SoundPlayer::Music ? 3 : 5;
}
uint8_t levelFor(uint8_t flags, SoundPlayer::Option channel) {
  return (flags & channel) ? 3 - ((flags >> shiftFor(channel)) & 3) : 0;
}
}

// Game thread posts one immutable cue. Rapid actions replace stale feedback.
void SoundPlayer::play(const Buzzer::Cue &cue) {
  if (!enabled(Effects)) return;
  auto old = pending.load();
  while ((!old || old->priority <= cue.priority) &&
         !pending.compare_exchange_weak(old, &cue)) {}
}

bool SoundPlayer::enabled(Option option) {
  return (options.load() & option) != 0;
}

void SoundPlayer::setGameMusic(uint8_t scene, bool isPreview) {
  musicRequest.store(scene | (isPreview ? GameMusic::previewBit : 0));
}

uint8_t SoundPlayer::volume(Option channel) {
  return levelFor(options.load(), channel);
}

bool SoundPlayer::adjustVolume(Option channel, int delta) {
  if (channel != Music && channel != Effects) return false;
  const uint8_t old = options.load();
  const int level = constrain(int(levelFor(old, channel)) + delta, 0, 3);
  const unsigned shift = shiftFor(channel);
  uint8_t updated = old & ~(channel | (3u << shift));
  if (level) updated |= channel | ((3 - level) << shift);
  if (updated != old && !saveOptions(updated)) return false;
  preview.store(channel);
  return true;
}

bool SoundPlayer::togglePitch() {
  if (!saveOptions(options.load() ^ HighPitch)) return false;
  preview.store(Music);
  return true;
}

bool SoundPlayer::saveOptions(uint8_t updated) {
#if defined(ARDUINO_ARCH_ESP32)
  Preferences prefs;
  if (!prefs.begin("gameaudio", false)) return false;
  bool saved = prefs.putUChar("options", updated) == 1;
  prefs.end();
  if (!saved) return false;
#endif
  options.store(updated);
  if (!(updated & Effects)) {
    pending.store(nullptr);
#if defined(ARDUINO_ARCH_ESP32)
    portENTER_CRITICAL(&_queueMux);
#endif
    _queueCount = _queueHead = _queueTail = 0;
#if defined(ARDUINO_ARCH_ESP32)
    portEXIT_CRITICAL(&_queueMux);
#endif
  }
  return true;
}

uint8_t SoundPlayer::_speakerPin = 255;
int SoundPlayer::_toneQueue[MAX_SOUND_TONE_SIZE];
int SoundPlayer::_durationQueue[MAX_SOUND_TONE_SIZE];
volatile int SoundPlayer::_queueCount = 0;
volatile int SoundPlayer::_queueHead = 0;
volatile int SoundPlayer::_queueTail = 0;
bool SoundPlayer::_playing = false;

unsigned long SoundPlayer::_stopAtMs = 0;

#if defined(ARDUINO_ARCH_ESP32)
TaskHandle_t SoundPlayer::_taskHandle = NULL;
portMUX_TYPE SoundPlayer::_queueMux = portMUX_INITIALIZER_UNLOCKED;
#endif

bool SoundPlayer::pushNote(int soundTone, int soundDurationMs) {
#if defined(ARDUINO_ARCH_ESP32)
  portENTER_CRITICAL(&_queueMux);
#endif

  if (_queueCount >= MAX_SOUND_TONE_SIZE) {
#if defined(ARDUINO_ARCH_ESP32)
    portEXIT_CRITICAL(&_queueMux);
#endif
    return false;
  }

  _toneQueue[_queueTail] = soundTone;
  _durationQueue[_queueTail] = soundDurationMs;
  _queueTail = (_queueTail + 1) % MAX_SOUND_TONE_SIZE;
  _queueCount++;

#if defined(ARDUINO_ARCH_ESP32)
  portEXIT_CRITICAL(&_queueMux);
#endif
  return true;
}

bool SoundPlayer::popNote(SoundNote *note) {
#if defined(ARDUINO_ARCH_ESP32)
  portENTER_CRITICAL(&_queueMux);
#endif

  if (_queueCount == 0) {
#if defined(ARDUINO_ARCH_ESP32)
    portEXIT_CRITICAL(&_queueMux);
#endif
    return false;
  }

  note->tone = _toneQueue[_queueHead];
  note->durationMs = _durationQueue[_queueHead];
  _queueHead = (_queueHead + 1) % MAX_SOUND_TONE_SIZE;
  _queueCount--;

#if defined(ARDUINO_ARCH_ESP32)
  portEXIT_CRITICAL(&_queueMux);
#endif
  return true;
}

void SoundPlayer::startTone(int soundTone, uint8_t level) {
#if defined(ARDUINO_ARCH_ESP32)
  // ledcWriteTone forces full duty on every note. Set frequency and duty
  // separately so even the first pulse uses the selected level.
  static constexpr uint16_t duty[] = {0, 32, 128, 511};
  if (ledcSetup(SOUND_LEDC_CHANNEL, soundTone, SOUND_LEDC_BITS))
    ledcWrite(SOUND_LEDC_CHANNEL, duty[level]);
  else
    stopTone();
#else
  (void)level;
  tone(_speakerPin, soundTone);
#endif
}

void SoundPlayer::stopTone() {
#if defined(ARDUINO_ARCH_ESP32)
  ledcWrite(SOUND_LEDC_CHANNEL, 0);
#else
  noTone(_speakerPin);
#endif
}

void SoundPlayer::servicePlayback() {
  if (_speakerPin == 255) {
    return;
  }

  uint32_t now = millis();
  const uint8_t sample = preview.exchange(0);
  const uint8_t flags = options.load();
  auto cue = pending.exchange(nullptr);
  if (sample || !(flags & Effects)) active = nullptr;
  if (sample) {
    playingChannel = sample;
    effectHz = sample == Music ? ((flags & HighPitch) ? 698 : 349) : 523;
    _stopAtMs = now + 180;
    _playing = flags & sample;
  } else if (cue && (flags & Effects) && (!active || cue->priority >= active->priority)) {
    active = cue;
    step = 0;
    _playing = false;
  }
  if (_playing && (!(flags & playingChannel) || int32_t(now - _stopAtMs) >= 0))
    _playing = false;
  if (!_playing && (flags & Effects)) {
    playingChannel = Effects;
    if (active && step == active->count) active = nullptr;
    SoundNote note{};
    if (active) {
      auto n = active->steps[step++];
      note = {n.hz, n.ms};
    } else {
      popNote(&note);
    }
    if (note.durationMs > 0) {
      effectHz = note.tone > 0 ? note.tone : 0;
      _stopAtMs = now + note.durationMs;
      _playing = true;
    }
  }
  fx.hz = _playing ? effectHz : 0;
  fx.level = levelFor(flags, static_cast<Option>(playingChannel));
  // Keep the music clock running through effects, including on fallback.
  uint8_t request = (flags & Music) ? musicRequest.load() : 0;
  melody.hz = music.tick(now, request, true, flags & HighPitch);
  melody.level = levelFor(flags, Music);
  if (!mixed) {
    static Buzzer::Voice last{};
    auto voice = _playing ? fx : melody;
    if (voice.hz != last.hz || voice.level != last.level) {
      if (voice.hz && voice.level) startTone(voice.hz, voice.level);
      else stopTone();
      last = voice;
    }
  }
}

void SoundPlayer::begin(uint8_t speakerPin) {
#if defined(ARDUINO_ARCH_ESP32)
  Preferences prefs;
  if (prefs.begin("gameaudio", false)) {
    options.store(prefs.getUChar("options", defaults));
    prefs.end();
  }
#endif
  _speakerPin = speakerPin;
  pinMode(_speakerPin, OUTPUT);
  digitalWrite(_speakerPin, LOW);

#if defined(ARDUINO_ARCH_ESP32)
#if !defined(WOKWI_CAP_TOUCH)
  mixed = Buzzer::beginOutput(speakerPin);
  Serial.println(mixed ? "Sound: two voices" : "Sound: LEDC fallback");
#endif
  if (!mixed) {
    ledcSetup(SOUND_LEDC_CHANNEL, SOUND_LEDC_IDLE_FREQ, SOUND_LEDC_BITS);
    ledcAttachPin(_speakerPin, SOUND_LEDC_CHANNEL);
    ledcWrite(SOUND_LEDC_CHANNEL, 0);
  }

  if (_taskHandle == NULL) {
    xTaskCreatePinnedToCore(
      soundTask,
      "sound",
      3072,
      NULL,
      2,
      &_taskHandle,
      1
    );
  }
#endif
}

bool SoundPlayer::enqueue(int soundTone, int soundDurationMs) {
  if (!enabled(Effects)) return true;
  if (!pushNote(soundTone, soundDurationMs)) {
    Serial.println("sound dropped");
    return false;
  }
  return true;
}

#if defined(ARDUINO_ARCH_ESP32)
void SoundPlayer::soundTask(void *param) {
  (void)param;

  for (;;) {
    servicePlayback();
#if !defined(WOKWI_CAP_TOUCH)
    if (mixed && (musicRequest.load() || fx.hz || _playing)) {
      Buzzer::output(melody, fx);
      continue;
    }
#endif
    vTaskDelay(1);
  }
}
#else
void SoundPlayer::update() {
  servicePlayback();
}
#endif
