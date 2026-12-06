#include "task_neopixel.h"

void task_neopixel(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.setBrightness(80);
  strip.clear();
  strip.show();

  uint32_t last_sample = 0;

  while (1) {
    uint32_t current_sample = glob_sample_count;
    if (current_sample != last_sample) {
      last_sample = current_sample;
      float temp = glob_temperature;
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

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}
