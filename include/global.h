#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

// Hardware pin definitions for YoloUNO (ESP32-S3)
#define PIN_LED           48
#define NEO_PIN           45
#define LED_COUNT         1
#define PIN_BOOT          0

// I2C bus pins shared between RED Grove I2C ports and right-header SCL/SDA pins
#define I2C_SDA_PIN       11
#define I2C_SCL_PIN       12

// 16x2 I2C LCD defaults (33 = 0x21 OhStem LCD; auto-probed with 0x27 / 0x3F fallback)
#define LCD_DEFAULT_ADDR  33
#define LCD_COLS          16
#define LCD_ROWS          2

// Shared inter-task sensor state
extern float glob_temperature;
extern float glob_humidity;
extern volatile uint32_t glob_sample_count;

#endif // __GLOBAL_H__
