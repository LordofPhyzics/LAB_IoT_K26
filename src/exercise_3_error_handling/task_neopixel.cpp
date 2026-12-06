#include "task_neopixel.h"

static inline bool is_sensor_error() {
  return (glob_sample_count > 0) &&
         (fabsf(glob_temperature) < 0.001f) &&
         (fabsf(glob_humidity) < 0.001f);
}

static void show_temp_color(Adafruit_NeoPixel &strip, float temp) {
  const char *color_name = "";
  if (temp < 20.0f) {
    strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
    color_name = "BLUE (<20 C)";
  } else if (temp < 28.0f) {
    strip.setPixelColor(0, strip.Color(0, 255, 0)); // Green
    color_name = "GREEN (20..28 C)";
  } else {
    strip.setPixelColor(0, strip.Color(255, 0, 0)); // Red
    color_name = "RED (>=28 C)";
  }
  strip.show();
  Serial.printf("[NeoPixel] Temp: %.2f C -> %s\n", temp, color_name);
}

void task_neopixel(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.setBrightness(80);
  strip.clear();
  strip.show();

  while (glob_sample_count == 0) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }

  uint32_t last_sample = 0;
  uint32_t last_blink_ms = 0;
  bool was_error = false;
  bool yellow_on = false;

  while (1) {
    if (is_sensor_error()) {
      uint32_t now = millis();
      if (!was_error || (now - last_blink_ms >= 500)) {
        yellow_on = !was_error ? true : !yellow_on;
        last_blink_ms = now;
        if (yellow_on) {
          strip.setPixelColor(0, strip.Color(255, 200, 0)); // Yellow
        } else {
          strip.setPixelColor(0, strip.Color(0, 0, 0));
        }
        strip.show();
      }
      if (!was_error) {
        Serial.println("[NeoPixel] ERROR (T=0, H=0) -> Blinking YELLOW");
        was_error = true;
      }
    } else {
      uint32_t current_sample = glob_sample_count;
      if (was_error || current_sample != last_sample) {
        last_sample = current_sample;
        if (was_error) {
          Serial.println("[NeoPixel] Error cleared -> Returning to normal mode");
          was_error = false;
        }
        show_temp_color(strip, glob_temperature);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
