#include "task_led_humidity.h"

static inline bool is_sensor_error() {
  return (glob_sample_count > 0) &&
         (fabsf(glob_temperature) < 0.001f) &&
         (fabsf(glob_humidity) < 0.001f);
}

static uint32_t get_half_period_ms(float humidity) {
  if (humidity < 40.0f) {
    return 1000; // 2.0 s full blink period
  }
  if (humidity <= 60.0f) {
    return 500;  // 1.0 s full blink period
  }
  return 250;    // 0.5 s fast blink period
}

static bool delay_unless_error(uint32_t total_ms) {
  uint32_t elapsed = 0;
  while (elapsed < total_ms) {
    if (is_sensor_error()) {
      return true;
    }
    vTaskDelay(pdMS_TO_TICKS(50));
    elapsed += 50;
  }
  return false;
}

void task_led_blinky(void *pvParameters) {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  while (glob_sample_count == 0) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }

  bool was_error = false;
  uint32_t last_logged_period = 0;

  while (1) {
    if (is_sensor_error()) {
      digitalWrite(PIN_LED, HIGH); // Steadily ON until error clears
      if (!was_error) {
        Serial.println("[LED] ERROR (T=0, H=0) -> Steadily ON");
        was_error = true;
        last_logged_period = 0;
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    if (was_error) {
      Serial.println("[LED] Error cleared -> Resuming humidity blink");
      was_error = false;
    }

    float humidity = glob_humidity;
    uint32_t half_period = get_half_period_ms(humidity);
    uint32_t full_period = half_period * 2;

    if (full_period != last_logged_period) {
      last_logged_period = full_period;
      Serial.printf("[LED] Humi: %.2f%% -> Blink period: %u ms\n", humidity, (unsigned)full_period);
    }

    digitalWrite(PIN_LED, HIGH);
    if (delay_unless_error(half_period)) {
      continue;
    }

    digitalWrite(PIN_LED, LOW);
    if (delay_unless_error(half_period)) {
      continue;
    }
  }
}
