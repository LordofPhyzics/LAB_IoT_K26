#include "temp_humi_monitor.h"
#include <stdio.h>

// Exercise 4 filter configuration
#define FILTER_SAMPLE_COUNT       5
#define FILTER_SAMPLE_INTERVAL_MS 100
#define TEMP_VARIATION_THRESHOLD  1.0f   // deg C (max - min)
#define HUMI_VARIATION_THRESHOLD  3.0f   // % RH  (max - min)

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

// Performs a fresh DHT20 acquisition via public async APIs so 100 ms sampling
// bypasses DHT20::read()'s built-in 1000 ms rate limiter without modifying lib/DHT20.
static bool read_dht20_fresh_sample(DHT20 &sensor, float &out_temp, float &out_humi) {
  if (sensor.requestData() != 0) {
    return false;
  }

  uint32_t start_ms = millis();
  while (sensor.isMeasuring()) {
    if (millis() - start_ms > 250) {
      return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }

  if (sensor.readData() < 0) {
    return false;
  }
  if (sensor.convert() != DHT20_OK) {
    return false;
  }

  float t = sensor.getTemperature();
  float h = sensor.getHumidity();
  if (isnan(t) || isnan(h)) {
    return false;
  }

  out_temp = t;
  out_humi = h;
  return true;
}

static void compute_stats(const float *vals, int count, float &out_avg, float &out_var) {
  float sum = 0.0f;
  float min_v = vals[0];
  float max_v = vals[0];
  for (int i = 0; i < count; ++i) {
    sum += vals[i];
    if (vals[i] < min_v) min_v = vals[i];
    if (vals[i] > max_v) max_v = vals[i];
  }
  out_avg = sum / (float)count;
  out_var = max_v - min_v;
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

static void wait_remainder_with_controls(uint32_t cycle_start_ms,
                                         bool &sim_error,
                                         bool &prev_boot,
                                         uint32_t &last_toggle_ms,
                                         LiquidCrystal_I2C &lcd) {
  while ((millis() - cycle_start_ms) < 5000) {
    if (check_sim_toggle(prev_boot, last_toggle_ms)) {
      sim_error = !sim_error;
      if (sim_error) {
        publish_error_state(lcd, "Simulated error ENABLED");
      } else {
        Serial.println("[Monitor] Simulated error CLEARED -> Reading sensor...");
        return;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void temp_humi_monitor(void *pvParameters) {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  bool dht_ok = dht20.begin();
  uint8_t lcd_addr = detect_lcd_address();
  Serial.printf("[Monitor] DHT20(0x38): %s | LCD address: 0x%02X (%u)\n",
                dht_ok ? "OK" : "NOT FOUND", lcd_addr, lcd_addr);

  LiquidCrystal_I2C lcd(lcd_addr, LCD_COLS, LCD_ROWS);
  lcd.begin();
  lcd.backlight();
  write_lcd_line(lcd, 0, "Ex4: Avg Filter");
  write_lcd_line(lcd, 1, "5x100ms sampling");
  vTaskDelay(pdMS_TO_TICKS(1000));

  bool sim_error = false;
  bool prev_boot = digitalRead(PIN_BOOT);
  uint32_t last_toggle_ms = 0;

  while (1) {
    uint32_t cycle_start_ms = millis();

    if (sim_error) {
      publish_error_state(lcd, "Simulated error ACTIVE");
      wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms, lcd);
      continue;
    }

    float t_samples[FILTER_SAMPLE_COUNT];
    float h_samples[FILTER_SAMPLE_COUNT];
    int valid_count = 0;

    Serial.println("\n[Ex4] Sampling DHT20 (5 samples @ 100 ms):");
    for (int i = 0; i < FILTER_SAMPLE_COUNT; ++i) {
      float t = 0.0f;
      float h = 0.0f;
      if (read_dht20_fresh_sample(dht20, t, h)) {
        t_samples[valid_count] = t;
        h_samples[valid_count] = h;
        valid_count++;
        Serial.printf("  Sample %d: T=%.2f C, H=%.2f%%\n", i + 1, t, h);
      } else {
        Serial.printf("  Sample %d: READ ERROR\n", i + 1);
      }

      if (i < FILTER_SAMPLE_COUNT - 1) {
        vTaskDelay(pdMS_TO_TICKS(FILTER_SAMPLE_INTERVAL_MS));
      }
    }

    if (valid_count == 0) {
      publish_error_state(lcd, "All 5 DHT20 reads failed");
    } else {
      float avg_t = 0.0f, var_t = 0.0f;
      float avg_h = 0.0f, var_h = 0.0f;
      compute_stats(t_samples, valid_count, avg_t, var_t);
      compute_stats(h_samples, valid_count, avg_h, var_h);

      bool accept_t = (var_t < TEMP_VARIATION_THRESHOLD);
      bool accept_h = (var_h < HUMI_VARIATION_THRESHOLD);

      if (accept_t) {
        glob_temperature = avg_t;
      }
      if (accept_h) {
        glob_humidity = avg_h;
      }
      glob_sample_count = glob_sample_count + 1;

      Serial.printf("[Ex4] Temp: avg=%.2f C, var=%.2f C (< %.2f) -> %s (global=%.2f C)\n",
                    avg_t, var_t, TEMP_VARIATION_THRESHOLD,
                    accept_t ? "ACCEPTED" : "REJECTED", glob_temperature);
      Serial.printf("[Ex4] Humi: avg=%.2f%%, var=%.2f%% (< %.2f) -> %s (global=%.2f%%)\n",
                    avg_h, var_h, HUMI_VARIATION_THRESHOLD,
                    accept_h ? "ACCEPTED" : "REJECTED", glob_humidity);

      char line0[LCD_COLS + 1];
      char line1[LCD_COLS + 1];
      snprintf(line0, sizeof(line0), "Temp:%5.1f%cC %s",
               glob_temperature, (char)223, accept_t ? "OK" : "RJ");
      snprintf(line1, sizeof(line1), "Humi:%5.1f %% %s",
               glob_humidity, accept_h ? "OK" : "RJ");
      write_lcd_line(lcd, 0, line0);
      write_lcd_line(lcd, 1, line1);
    }

    wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms, lcd);
  }
}
