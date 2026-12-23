#ifndef _BOARD_H_
#define _BOARD_H_

// Pin map per target. TOTORO_REV_A is the custom ESP32-S3 handheld in
// hardware/; everything else is the ESP32 dev board with an ILI9341 module.

#if defined(TOTORO_REV_A)

// Buttons: active low with 100 k pull-ups on the board.
#define BTN_LEFT_PIN  5
#define BTN_HOME_PIN  6
#define BTN_RIGHT_PIN 7

// Clock (DS3231) and step counter (LSM6DSL) share the main I2C bus.
#define I2C_SDA_PIN 1
#define I2C_SCL_PIN 2
#define RTC_INT_PIN 15
#define IMU_INT1_PIN 16
#define IMU_INT2_PIN 17

// Capacitive touch has its own I2C bus, powered from the display rail.
#define CTP_SDA_PIN 8
#define CTP_SCL_PIN 13
#define CTP_RST_PIN 38
#define TOUCH_IRQ 18

// TPS22917 load switch for the panel and touch controller. The panel must
// not see driven inputs while it is unpowered.
#define DISP_PWR_EN_PIN 47

// MAX98357A I2S amplifier; AMP_EN high selects the left channel, low shuts
// the amplifier down.
#define I2S_BCLK_PIN 39
#define I2S_LRCLK_PIN 40
#define I2S_DIN_PIN 41
#define AMP_EN_PIN 42
#define SOUND_I2S 1
#define SPEAKER_PIN AMP_EN_PIN

#define BAT_ADC_PIN 4

#else

#define BTN_LEFT_PIN  13
#define BTN_HOME_PIN  27
#define BTN_RIGHT_PIN 14
#define SPEAKER_PIN 16 //D0 - GPIO16

#if defined(ARDUINO_ARCH_ESP32)
#define TOUCH_IRQ 21
#else
#define TOUCH_IRQ 5
#endif

#endif

// Capacitive touch: the Wokwi FT6206 and the Rev A panel. Resistive XPT2046
// builds calibrate through TFT_eSPI instead.
#if defined(WOKWI_CAP_TOUCH) || defined(TOTORO_REV_A)
#define CAP_TOUCH 1
#endif

#endif
