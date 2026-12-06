#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "global.h"
#include "temp_humi_monitor.h"

// ============================================================================
// LAB 3 - BASE MANUAL: DHT20 + 16x2 LCD + Lab 2 LED & NeoPixel Tasks
// Platform: YoloUNO (ESP32-S3)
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

void neo_blinky(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.setBrightness(80);
  strip.clear();
  strip.show();

  while (1) {
    strip.setPixelColor(0, strip.Color(255, 0, 0));
    strip.show();
    vTaskDelay(pdMS_TO_TICKS(500));

    strip.setPixelColor(0, strip.Color(0, 0, 0));
    strip.show();
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== LAB 3: Manual Base (DHT20 + 16x2 LCD + FreeRTOS) ===");

  xTaskCreate(led_blinky,        "LED Control",   4096, NULL, 2, NULL);
  xTaskCreate(neo_blinky,        "NEO Control",   4096, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "TEMP and HUMI", 6144, NULL, 2, NULL);
}

void loop() {
  // All logic executes in FreeRTOS tasks
}
