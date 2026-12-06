#include "temp_humi_monitor.h"
#include "ema_filter.h"
#include <stdio.h>

// Exponential Moving Average (EMA) smoothing factors (0 < alpha <= 1)
#define EMA_TEMP_ALPHA 0.30f
#define EMA_HUMI_ALPHA 0.30f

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

static void publish_error_state(LiquidCrystal_I2C &lcd,
                                EMAFilter &ema_temp,
                                EMAFilter &ema_humi,
                                const char *reason) {
  ema_temp.reset();
  ema_humi.reset();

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
                                         LiquidCrystal_I2C &lcd,
                                         EMAFilter &ema_temp,
                                         EMAFilter &ema_humi) {
  while ((millis() - cycle_start_ms) < 5000) {
    if (check_sim_toggle(prev_boot, last_toggle_ms)) {
      sim_error = !sim_error;
      if (sim_error) {
        publish_error_state(lcd, ema_temp, ema_humi, "Simulated error ENABLED");
      } else {
        Serial.println("[Monitor] Simulated error CLEARED -> Re-anchoring EMA...");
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
  write_lcd_line(lcd, 0, "Ex5: EMA Filter");
  write_lcd_line(lcd, 1, "Initializing...");
  vTaskDelay(pdMS_TO_TICKS(1000));

  EMAFilter ema_temp(EMA_TEMP_ALPHA);
  EMAFilter ema_humi(EMA_HUMI_ALPHA);

  bool sim_error = false;
  bool prev_boot = digitalRead(PIN_BOOT);
  uint32_t last_toggle_ms = 0;

  while (1) {
    uint32_t cycle_start_ms = millis();

    if (sim_error) {
      publish_error_state(lcd, ema_temp, ema_humi, "Simulated error ACTIVE");
      wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms,
                                   lcd, ema_temp, ema_humi);
      continue;
    }

    float raw_t = 0.0f;
    float raw_h = 0.0f;
    if (!read_dht20_fresh_sample(dht20, raw_t, raw_h)) {
      publish_error_state(lcd, ema_temp, ema_humi, "DHT20 read FAILED");
    } else {
      float est_t = ema_temp.update(raw_t);
      float est_h = ema_humi.update(raw_h);

      glob_temperature = est_t;
      glob_humidity = est_h;
      glob_sample_count = glob_sample_count + 1;

      Serial.printf("\n[Ex5-EMA] Temp: Raw=%.2f C -> EMA=%.2f C (alpha=%.2f)\n",
                    raw_t, est_t, ema_temp.alpha);
      Serial.printf("[Ex5-EMA] Humi: Raw=%.2f%% -> EMA=%.2f%% (alpha=%.2f)\n",
                    raw_h, est_h, ema_humi.alpha);

      char line0[LCD_COLS + 1];
      char line1[LCD_COLS + 1];
      snprintf(line0, sizeof(line0), "T:%4.1f%cC a:%.2f", est_t, (char)223, ema_temp.alpha);
      snprintf(line1, sizeof(line1), "H:%4.1f%%  a:%.2f", est_h, ema_humi.alpha);
      write_lcd_line(lcd, 0, line0);
      write_lcd_line(lcd, 1, line1);
    }

    wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms,
                                 lcd, ema_temp, ema_humi);
  }
}
