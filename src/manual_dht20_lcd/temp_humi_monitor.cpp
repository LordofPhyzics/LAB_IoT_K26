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

void temp_humi_monitor(void *pvParameters) {
  // Initialize I2C on GPIO 11 (SDA) & GPIO 12 (SCL) BEFORE dht20.begin() / lcd.begin(),
  // because both libraries invoke parameterless Wire.begin().
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  bool dht_ok = dht20.begin();
  uint8_t lcd_addr = detect_lcd_address();

  Serial.printf("[Monitor] DHT20(0x38): %s | LCD address: 0x%02X (%u)\n",
                dht_ok ? "OK" : "NOT FOUND", lcd_addr, lcd_addr);

  LiquidCrystal_I2C lcd(lcd_addr, LCD_COLS, LCD_ROWS);
  lcd.begin();
  lcd.backlight();
  write_lcd_line(lcd, 0, "LAB3 DHT20 + LCD");
  write_lcd_line(lcd, 1, "Initializing...");
  vTaskDelay(pdMS_TO_TICKS(1000));

  while (1) {
    int status = dht20.read();
    float temperature = dht20.getTemperature();
    float humidity = dht20.getHumidity();

    if (status != DHT20_OK || isnan(temperature) || isnan(humidity)) {
      Serial.println("Failed to read from DHT sensor!");
      temperature = -1.0f;
      humidity = -1.0f;

      glob_temperature = temperature;
      glob_humidity = humidity;
      glob_sample_count = glob_sample_count + 1;

      write_lcd_line(lcd, 0, "Sensor Error!");
      write_lcd_line(lcd, 1, "Check DHT20 I2C");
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

    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}
