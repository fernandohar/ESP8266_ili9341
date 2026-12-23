#ifndef _BOARD_H_
#define _BOARD_H_

// Pin map for the Rev A handheld (ESP32-S3). Define TOTORO_REV_A in PlatformIO.
#if defined(TOTORO_REV_A)

#define BTN_LEFT_PIN  5
#define BTN_MODE_PIN  6
#define BTN_HOME_PIN  15
#define BTN_RIGHT_PIN 7

#else

#define BTN_LEFT_PIN  13
#define BTN_HOME_PIN  27
#define BTN_RIGHT_PIN 14

#endif

#endif