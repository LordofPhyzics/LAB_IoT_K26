#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"
#include "task_led_humidity.h"

// ============================================================================
// LAB 3 - EXERCISE 2: Humidity-based LED Blinky (+ Exercise 1 NeoPixel)
//   - Humidity < 40%      -> LED blinks every 2.0 s (1000 ms ON / 1000 ms OFF)
//   - Humidity 40% - 60%  -> LED blinks every 1.0 s ( 500 ms ON /  500 ms OFF)
//   - Humidity > 60%      -> LED blinks every 0.5 s ( 250 ms ON /  250 ms OFF)
// Runs concurrently with Exercise 1 temperature-driven NeoPixel task.
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 2: Humidity LED Blinky + NeoPixel ===");

  xTaskCreate(task_led_blinky,   "task_led_blinky",   4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
