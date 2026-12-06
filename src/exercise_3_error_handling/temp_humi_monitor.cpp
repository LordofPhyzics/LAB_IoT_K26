#include "temp_humi_monitor.h"
#include <stdio.h>

DHT20 dht20;

uint8_t detect_lcd_address() {
  const uint8_t candidates[] = { LCD_DEFAULT_ADDR, 0x27, 0x3F };
  for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) {
      return candidates[i];
    }
  }
  return LCD_DEFAULT_ADDR;
}

static void write_lcd_line(LiquidCrystal_I2C &lcd, uint8_t row, const char *text) {
  char buf[LCD_COLS + 1];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

static void publish_error_state(LiquidCrystal_I2C &lcd, const char *reason) {
  glob_temperature = 0.0f;
  glob_humidity = 0.0f;
  glob_sample_count = glob_sample_count + 1;

  Serial.printf("[Monitor] %s -> T=0.00 C, H=0.00%% (ERROR STATE)\n", reason);
  write_lcd_line(lcd, 0, "SENSOR ERROR!");
  write_lcd_line(lcd, 1, "T=0.0C   H=0.0%");
}

static bool check_sim_toggle(bool &prev_boot, uint32_t &last_toggle_ms) {
  bool toggled = false;

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'e' || c == 'E') {
      toggled = true;
    }
  }

  bool cur_boot = digitalRead(PIN_BOOT);
  uint32_t now = millis();
  if (cur_boot == LOW && prev_boot == HIGH && (now - last_toggle_ms > 300)) {
    last_toggle_ms = now;
    toggled = true;
  }
  prev_boot = cur_boot;

  return toggled;
}

static bool wait_cycle_with_controls(uint32_t wait_ms,
                                     bool &sim_error,
                                     bool &prev_boot,
                                     uint32_t &last_toggle_ms,
                                     LiquidCrystal_I2C &lcd) {
  uint32_t elapsed = 0;
  while (elapsed < wait_ms) {
    if (check_sim_toggle(prev_boot, last_toggle_ms)) {
      sim_error = !sim_error;
      if (sim_error) {
        publish_error_state(lcd, "Simulated error ENABLED");
      } else {
        Serial.println("[Monitor] Simulated error CLEARED -> Reading sensor...");
        return true; // Trigger immediate sensor refresh
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    elapsed += 100;
  }
  return false;
}

void temp_humi_monitor(void *pvParameters) {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  bool dht_ok = dht20.begin();
  uint8_t lcd_addr = detect_lcd_address();
  Serial.printf("[Monitor] DHT20(0x38): %s | LCD address: 0x%02X (%u)\n",
                dht_ok ? "OK" : "NOT FOUND", lcd_addr, lcd_addr);
  Serial.println("[Monitor] Tip: Unplug DHT20, press BOOT (GPIO 0), or send 'e' in Serial to toggle error (T=0, H=0).");

  LiquidCrystal_I2C lcd(lcd_addr, LCD_COLS, LCD_ROWS);
  lcd.begin();
  lcd.backlight();
  write_lcd_line(lcd, 0, "Ex3: ErrorCheck");
  write_lcd_line(lcd, 1, "Reading DHT20...");
  vTaskDelay(pdMS_TO_TICKS(1000));

  bool sim_error = false;
  bool prev_boot = digitalRead(PIN_BOOT);
  uint32_t last_toggle_ms = 0;

  while (1) {
    if (sim_error) {
      publish_error_state(lcd, "Simulated error ACTIVE");
    } else {
      int status = dht20.read();
      float temperature = dht20.getTemperature();
      float humidity = dht20.getHumidity();

      if (status != DHT20_OK || isnan(temperature) || isnan(humidity)) {
        publish_error_state(lcd, "DHT20 read FAILED");
      } else {
        glob_temperature = temperature;
        glob_humidity = humidity;
        glob_sample_count = glob_sample_count + 1;

        Serial.printf("Humidity: %.2f%%  Temperature: %.2f C\n", humidity, temperature);

        char line0[LCD_COLS + 1];
        char line1[LCD_COLS + 1];
        snprintf(line0, sizeof(line0), "Temp: %5.1f %cC", temperature, (char)223);
        snprintf(line1, sizeof(line1), "Humi: %5.1f %%", humidity);
        write_lcd_line(lcd, 0, line0);
        write_lcd_line(lcd, 1, line1);
      }
    }

    wait_cycle_with_controls(5000, sim_error, prev_boot, last_toggle_ms, lcd);
  }
}
