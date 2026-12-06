#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"
#include "task_led_humidity.h"

// ============================================================================
// LAB 3 - EXERCISE 3: Error Handling & Visual Feedback (T=0 & H=0)
//   - Error condition (glob_temperature == 0 && glob_humidity == 0):
//       * NeoPixel blinks YELLOW (500 ms ON / 500 ms OFF)
//       * On-board LED (GPIO 48) stays steadily ON
//       * LCD displays "SENSOR ERROR!"
//   - Normal recovery automatically restores Exercise 1 & 2 behaviors.
//   - Error triggers: real DHT20 read failure, BOOT button (GPIO 0), or Serial 'e'.
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 3: Error Handling & Visual Feedback ===");

  xTaskCreate(task_led_blinky,   "task_led_blinky",   4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
