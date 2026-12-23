#pragma once
#include "BuzzerMix.h"
#if defined(ARDUINO_ARCH_ESP32) && !defined(WOKWI_CAP_TOUCH)
#include <driver/i2s.h>

// I2S serializes 32 PWM bits per audio sample. Only data-out is routed,
// so the stock passive buzzer stays on GPIO16 and no DAC is needed.
namespace Buzzer {
static constexpr i2s_port_t port = I2S_NUM_1;
inline bool beginOutput(int pin) {
  i2s_config_t config{};
  config.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_TX);
  config.sample_rate = 32000;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  config.dma_buf_count = 4;
  config.dma_buf_len = 64;
  config.tx_desc_auto_clear = true;
  if (i2s_driver_install(port, &config, 0, nullptr) != ESP_OK) return false;
  i2s_pin_config_t pins{};
  pins.mck_io_num = pins.bck_io_num = pins.ws_io_num = pins.data_in_num = I2S_PIN_NO_CHANGE;
  pins.data_out_num = pin;
  if (i2s_set_pin(port, &pins) == ESP_OK) return true;
  i2s_driver_uninstall(port);
  return false;
}
inline void output(Voice m, Voice f) {
  static Mixer mixer;
  uint32_t frames[64];
  for (auto &word : frames) word = mixer.frame(m,f);
  size_t written;
  if (i2s_write(port,frames,sizeof(frames),&written,portMAX_DELAY) != ESP_OK)
    vTaskDelay(1);
}
}
#endif
