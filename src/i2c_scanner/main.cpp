#include <Arduino.h>
#include <Wire.h>

// ============================================================================
// LAB 3 - DIAGNOSTIC UTILITY: I2C Bus Scanner for YoloUNO (ESP32-S3)
// Scans GPIO 11 (SDA) and GPIO 12 (SCL) shared by RED Grove ports and headers.
// ============================================================================

#define I2C_SDA_PIN 11
#define I2C_SCL_PIN 12

static const char *identify_device(uint8_t addr) {
  switch (addr) {
    case 0x38: return "DHT20 Temperature & Humidity Sensor";
    case 0x21: return "16x2 I2C LCD (OhStem default, dec 33)";
    case 0x27: return "16x2 I2C LCD (PCF8574 default)";
    case 0x3F: return "16x2 I2C LCD (PCF8574A default)";
    default:   return "Unknown I2C device";
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Serial.println("\n=== YoloUNO I2C Scanner (SDA=GPIO11, SCL=GPIO12) ===");
}

void loop() {
  int found = 0;
  bool has_dht20 = false;
  bool has_lcd = false;

  Serial.println("Scanning I2C bus (0x01..0x7E)...");
  for (uint8_t addr = 1; addr < 127; ++addr) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
      Serial.printf("  [FOUND] 0x%02X (dec %3u) -> %s\n", addr, addr, identify_device(addr));
      found++;
      if (addr == 0x38) has_dht20 = true;
      if (addr == 0x21 || addr == 0x27 || addr == 0x3F) has_lcd = true;
    } else if (err == 4) {
      Serial.printf("  [ERROR] Unknown bus error at 0x%02X\n", addr);
    }
  }

  if (found == 0) {
    Serial.println("  No I2C devices found! Check SDA (GPIO11), SCL (GPIO12), VCC, and GND.");
  } else {
    Serial.printf("Scan complete: %d device(s) found.\n", found);
    if (!has_dht20) {
      Serial.println("  -> Tip: DHT20 (0x38) not detected. Check Grove RED I2C port cable.");
    }
    if (!has_lcd) {
      Serial.println("  -> Tip: LCD not detected. Swap SDA/SCL check, or if backlight is dim on 3.3V try 5V VCC.");
    }
  }

  Serial.println();
  delay(3000);
}
