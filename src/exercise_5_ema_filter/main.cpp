#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"
#include "task_led_humidity.h"

// ============================================================================
// LAB 3 - EXERCISE 5 (EMA): Exponential Moving Average Filter
//   - Smooths DHT20 readings over time:
//       filtered = alpha * raw + (1 - alpha) * filtered
//   - Parameters: EMA_TEMP_ALPHA = 0.30, EMA_HUMI_ALPHA = 0.30
//   - Preserves Exercise 1 (NeoPixel), Exercise 2 (LED), Exercise 3 (Error), & LCD.
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 5 (EMA): Exponential Moving Average Filter ===");

  xTaskCreate(task_led_blinky,   "task_led_blinky",   4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
