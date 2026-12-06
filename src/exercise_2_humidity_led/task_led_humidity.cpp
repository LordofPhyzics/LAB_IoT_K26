#include "task_led_humidity.h"

static uint32_t get_half_period_ms(float humidity) {
  if (humidity < 40.0f) {
    return 1000; // 2.0 s full blink period
  }
  if (humidity <= 60.0f) {
    return 500;  // 1.0 s full blink period
  }
  return 250;    // 0.5 s fast blink period
}

void task_led_blinky(void *pvParameters) {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // Wait for first valid sensor sample so LED does not start in false low-humidity mode
  while (glob_sample_count == 0) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }

  uint32_t last_logged_period = 0;

  while (1) {
    float humidity = glob_humidity;
    uint32_t half_period = get_half_period_ms(humidity);
    uint32_t full_period = half_period * 2;

    if (full_period != last_logged_period) {
      last_logged_period = full_period;
      Serial.printf("[LED] Humi: %.2f%% -> Blink period: %u ms\n", humidity, (unsigned)full_period);
    }

    digitalWrite(PIN_LED, HIGH);
    vTaskDelay(pdMS_TO_TICKS(half_period));

    digitalWrite(PIN_LED, LOW);
    vTaskDelay(pdMS_TO_TICKS(half_period));
  }
}
