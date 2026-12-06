#include "temp_humi_monitor.h"
#include "kalman_filter.h"
#include <stdio.h>

// Stage 1: Median-of-3 window
#define MEDIAN_SAMPLE_COUNT       3
#define MEDIAN_SAMPLE_INTERVAL_MS 100

// Stage 2: 1D Kalman Filter parameters (Q, R, P0)
#define KF_TEMP_Q  0.01f
#define KF_TEMP_R  0.10f
#define KF_HUMI_Q  0.05f
#define KF_HUMI_R  0.50f
#define KF_INIT_P  1.0f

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

static float pick_median_or_fallback(const float *vals, int count) {
  if (count >= 3) {
    return median3(vals[0], vals[1], vals[2]);
  }
  if (count == 2) {
    return 0.5f * (vals[0] + vals[1]);
  }
  return vals[0];
}

static void publish_error_state(LiquidCrystal_I2C &lcd,
                                KalmanFilter1D &kf_temp,
                                KalmanFilter1D &kf_humi,
                                const char *reason) {
  kf_temp.reset();
  kf_humi.reset();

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
                                         KalmanFilter1D &kf_temp,
                                         KalmanFilter1D &kf_humi) {
  while ((millis() - cycle_start_ms) < 5000) {
    if (check_sim_toggle(prev_boot, last_toggle_ms)) {
      sim_error = !sim_error;
      if (sim_error) {
        publish_error_state(lcd, kf_temp, kf_humi, "Simulated error ENABLED");
      } else {
        Serial.println("[Monitor] Simulated error CLEARED -> Re-anchoring Kalman...");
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
  write_lcd_line(lcd, 0, "Ex5: Kalman+Med");
  write_lcd_line(lcd, 1, "Initializing...");
  vTaskDelay(pdMS_TO_TICKS(1000));

  KalmanFilter1D kf_temp(KF_TEMP_Q, KF_TEMP_R, KF_INIT_P);
  KalmanFilter1D kf_humi(KF_HUMI_Q, KF_HUMI_R, KF_INIT_P);

  bool sim_error = false;
  bool prev_boot = digitalRead(PIN_BOOT);
  uint32_t last_toggle_ms = 0;

  while (1) {
    uint32_t cycle_start_ms = millis();

    if (sim_error) {
      publish_error_state(lcd, kf_temp, kf_humi, "Simulated error ACTIVE");
      wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms,
                                   lcd, kf_temp, kf_humi);
      continue;
    }

    float t_raw[MEDIAN_SAMPLE_COUNT] = {0};
    float h_raw[MEDIAN_SAMPLE_COUNT] = {0};
    int valid_count = 0;

    for (int i = 0; i < MEDIAN_SAMPLE_COUNT; ++i) {
      float t = 0.0f;
      float h = 0.0f;
      if (read_dht20_fresh_sample(dht20, t, h)) {
        t_raw[valid_count] = t;
        h_raw[valid_count] = h;
        valid_count++;
      }
      if (i < MEDIAN_SAMPLE_COUNT - 1) {
        vTaskDelay(pdMS_TO_TICKS(MEDIAN_SAMPLE_INTERVAL_MS));
      }
    }

    if (valid_count == 0) {
      publish_error_state(lcd, kf_temp, kf_humi, "All 3 DHT20 reads failed");
    } else {
      float med_t = pick_median_or_fallback(t_raw, valid_count);
      float med_h = pick_median_or_fallback(h_raw, valid_count);

      float est_t = kf_temp.update(med_t);
      float est_h = kf_humi.update(med_h);

      glob_temperature = est_t;
      glob_humidity = est_h;
      glob_sample_count = glob_sample_count + 1;

      if (valid_count == 3) {
        Serial.printf("\n[Ex5] Raw3 T=[%.2f, %.2f, %.2f] -> Med=%.2f -> Kalman=%.2f C (K=%.3f)\n",
                      t_raw[0], t_raw[1], t_raw[2], med_t, est_t, kf_temp.k);
        Serial.printf("[Ex5] Raw3 H=[%.2f, %.2f, %.2f] -> Med=%.2f -> Kalman=%.2f%% (K=%.3f)\n",
                      h_raw[0], h_raw[1], h_raw[2], med_h, est_h, kf_humi.k);
      } else {
        Serial.printf("\n[Ex5] Partial (%d/3) T: Med=%.2f -> Kalman=%.2f C (K=%.3f)\n",
                      valid_count, med_t, est_t, kf_temp.k);
        Serial.printf("[Ex5] Partial (%d/3) H: Med=%.2f -> Kalman=%.2f%% (K=%.3f)\n",
                      valid_count, med_h, est_h, kf_humi.k);
      }

      char line0[LCD_COLS + 1];
      char line1[LCD_COLS + 1];
      snprintf(line0, sizeof(line0), "T:%4.1f%cC K:%.2f", est_t, (char)223, kf_temp.k);
      snprintf(line1, sizeof(line1), "H:%4.1f%%  K:%.2f", est_h, kf_humi.k);
      write_lcd_line(lcd, 0, line0);
      write_lcd_line(lcd, 1, line1);
    }

    wait_remainder_with_controls(cycle_start_ms, sim_error, prev_boot, last_toggle_ms,
                                 lcd, kf_temp, kf_humi);
  }
}
