#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"
#include "task_led_humidity.h"

// ============================================================================
// LAB 3 - EXERCISE 5: Advanced Filter (Median-of-3 + 1D Kalman Filter)
//   - Stage 1: Median-of-3 rejects transient impulse spikes/outliers.
//   - Stage 2: 1D Kalman Filter (Q_T=0.01, R_T=0.10; Q_H=0.05, R_H=0.50)
//              adaptively smooths Gaussian sensor noise while tracking drifts.
//   - Preserves Exercise 1 (NeoPixel), Exercise 2 (LED), Exercise 3 (Error), & LCD.
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 5: Median-of-3 + 1D Kalman Filter ===");

  xTaskCreate(task_led_blinky,   "task_led_blinky",   4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
