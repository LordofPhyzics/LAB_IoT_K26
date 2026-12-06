#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"
#include "task_led_humidity.h"

// ============================================================================
// LAB 3 - EXERCISE 4: 5-Sample Average Filter with Variation Threshold
//   - Samples DHT20 5 times with 100 ms intervals using non-rate-limited async APIs.
//   - Updates glob_temperature if variation (max - min) < 1.0 C.
//   - Updates glob_humidity    if variation (max - min) < 3.0 %.
//   - Preserves Exercise 1 (NeoPixel), Exercise 2 (LED), Exercise 3 (Error), & LCD.
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 4: 5-Sample Average Filter ===");

  xTaskCreate(task_led_blinky,   "task_led_blinky",   4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
