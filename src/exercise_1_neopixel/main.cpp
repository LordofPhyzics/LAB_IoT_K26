#include <Arduino.h>
#include "global.h"
#include "temp_humi_monitor.h"
#include "task_neopixel.h"

// ============================================================================
// LAB 3 - EXERCISE 1: NeoPixel as Temperature Value Indicator
//   - TEMP < 20 C        -> Blue
//   - 20 C <= TEMP < 28C -> Green
//   - TEMP >= 28 C       -> Red
// Updates every 5 seconds when a new sensor reading arrives.
// ============================================================================

void led_blinky(void *pvParameters) {
  pinMode(PIN_LED, OUTPUT);

  while (1) {
    digitalWrite(PIN_LED, HIGH);
    vTaskDelay(pdMS_TO_TICKS(1000));
    digitalWrite(PIN_LED, LOW);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3 - Exercise 1: NeoPixel Temperature Indicator ===");

  xTaskCreate(led_blinky,        "led_blinky",        4096, NULL, 2, NULL);
  xTaskCreate(task_neopixel,     "task_neopixel",     4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "temp_humi_monitor", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
