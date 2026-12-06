# LAB 3 — YoloUNO (ESP32-S3) Multi-Environment PlatformIO Project

This folder is a self-contained **PlatformIO** workspace for **LAB 3 (Working with I²C — DHT20 & 16×2 LCD with FreeRTOS)** on the **YoloUNO (ESP32-S3)** board, organized in the same multi-environment layout as `LAB2_Yolo_UNO`.

---

## 1. Project Structure

```text
LAB3_Yolo_UNO/
├── platformio.ini                  # 7 environments (manual_base, exercise_1..5, i2c_scanner)
├── README.md                       # Hardware wiring, build/flash instructions, test checklist
├── EXPLANATIONS_EX4_EX5.md         # Ready-to-submit explanations for Exercise 4 & Exercise 5
├── boards/
│   └── yolo_uno.json               # YoloUNO ESP32-S3 board definition
├── .vscode/                        # VS Code PlatformIO recommendations & settings
├── lib/
│   ├── DHT20/                      # Local DHT20 driver (from Support Files)
│   └── LCD/                        # Local LiquidCrystal_I2C driver (from Support Files)
├── include/
│   ├── global.h                    # Pin macros + extern glob_temperature, glob_humidity, glob_sample_count
│   └── temp_humi_monitor.h         # Sensor/LCD task + LCD address auto-detection declaration
└── src/
    ├── global.cpp                  # Shared globals definitions
    ├── manual_dht20_lcd/           # [env:manual_base] Lab 3 Manual Steps 1–6 (DHT20 + LCD + Lab2 tasks)
    ├── exercise_1_neopixel/        # [env:exercise_1] NeoPixel color by temperature
    ├── exercise_2_humidity_led/    # [env:exercise_2] LED blink speed by humidity (+ Ex1 NeoPixel)
    ├── exercise_3_error_handling/  # [env:exercise_3] T=0 & H=0 error detection & visual alert
    ├── exercise_4_average_filter/  # [env:exercise_4] 5-sample (100 ms) average filter + variation gate
    ├── exercise_5_advanced_filter/ # [env:exercise_5] Median-of-3 + 1D Kalman Filter
    └── i2c_scanner/                # [env:i2c_scanner] I2C bus diagnostic scanner
```

---

## 2. Hardware Wiring (Including LCD on `SCL`, `SDA`, `3.3V`, `G`)

On the **YoloUNO (ESP32-S3)**, the right-side header pins **`SCL`** (`GPIO 12`) and **`SDA`** (`GPIO 11`) are electrically connected to the **same shared I²C bus** as the four RED Grove `I2C1`–`I2C4` ports (and `A4`/`A5`).

| Component | Pin | YoloUNO Pin | ESP32-S3 GPIO | Notes |
| :--- | :---: | :---: | :---: | :--- |
| **DHT20** | `VCC` / `GND` / `SDA` / `SCL` | Any RED Grove `I2C` port | `3.3V`, `GND`, `GPIO 11`, `GPIO 12` | Fixed I²C address `0x38` |
| **16×2 I²C LCD** | `SCL` | `SCL` (right header) or RED `I2C` | **`GPIO 12`** | Shared I²C clock |
| **16×2 I²C LCD** | `SDA` | `SDA` (right header) or RED `I2C` | **`GPIO 11`** | Shared I²C data |
| **16×2 I²C LCD** | `VCC` | `3.3V` (try first) or `5V` | Power rail | See contrast note below |
| **16×2 I²C LCD** | `GND` | `G` / `GND` | Common ground | Common reference |
| **On-board LED** | Built-in | `D13` | `GPIO 48` | Used in Lab 2 & Ex 2–5 |
| **On-board NeoPixel** | Built-in | `Neo` | `GPIO 45` | Used in Lab 2 & Ex 1–5 |
| **BOOT Button** | Built-in | `BOOT` | `GPIO 0` | Toggles simulated error in Ex 3–5 |

### Important LCD Notes (`3.3V` vs `5V` & I²C Address)
1. **Using `3.3V` first is safe**: Plugging the LCD into `SCL`, `SDA`, `3.3V`, and `G` works cleanly for 3.3V OhStem LCDs and is safe for ESP32-S3 logic levels.
2. **If backlight is dim or boxes/no text appear at `3.3V`**: Generic PCF8574 16×2 LCDs often require 5V for LCD glass contrast. Adjust the blue contrast potentiometer on the backpack first; if still invisible, move **only the LCD `VCC` wire to `5V`** (keep `SDA` → `GPIO 11`, `SCL` → `GPIO 12`, `GND` → `G`, and keep **DHT20 on `3.3V`**).
3. **Automatic I²C Address Detection**: The firmware automatically probes `{ 33 (0x21), 0x27, 0x3F }` on startup (falling back to `33`) and prints the detected LCD address on the Serial Monitor (`115200` baud).

---

## 3. How to Build and Flash

### Option A: VS Code PlatformIO Switcher (GUI)
1. Open VS Code -> `File` -> `Open Folder...` -> select `LAB3_Yolo_UNO`.
2. On the bottom status bar, click the environment switcher (e.g. `Default (manual_base)`) and choose:
   - `env:i2c_scanner` — Verify `0x38` (DHT20) and LCD address (`0x21`/`0x27`/`0x3F`)
   - `env:manual_base` — Base Lab 3 Manual (DHT20 + LCD + Lab 2 blinky)
   - `env:exercise_1` — Exercise 1: NeoPixel Temperature Indicator
   - `env:exercise_2` — Exercise 2: Humidity-based LED Blinky (+ Ex 1 NeoPixel)
   - `env:exercise_3` — Exercise 3: Error Handling & Visual Feedback (`T=0, H=0`)
   - `env:exercise_4` — Exercise 4: 5-Sample Average Filter with Variation Threshold
   - `env:exercise_5` — Exercise 5: Advanced Filter (Median-of-3 + 1D Kalman Filter)
3. Click **Build (`✓`)** then **Upload (`→`)**, and open **Serial Monitor** (`115200` baud).

### Option B: PlatformIO CLI (PowerShell)
```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"

# Build all 7 environments
& $pio run -e manual_base -e exercise_1 -e exercise_2 -e exercise_3 -e exercise_4 -e exercise_5 -e i2c_scanner

# Upload a specific exercise (example: Exercise 1) and open monitor
& $pio run -e exercise_1 -t upload -t monitor
```

*Bootloader tip:* If upload fails to find the COM port, hold **BOOT (`GPIO 0`)** -> plug in USB -> release **BOOT** -> click **Upload** -> press **RST**.

---

## 4. Verification Checklist per Exercise

1. **`i2c_scanner`**: Serial Monitor lists `0x38` (`DHT20`) and your LCD address (`0x21`, `0x27`, or `0x3F`).
2. **`manual_base`**: Serial prints humidity & temperature every 5 s; 16×2 LCD updates cleanly without flicker; on-board LED (1 s) and NeoPixel (0.5 s red) blink concurrently.
3. **`exercise_1`**: NeoPixel updates every 5 s: **Blue** (`< 20°C`), **Green** (`20°C <= T < 28°C`), **Red** (`>= 28°C`). *(Warm the DHT20 gently with fingers/breath to cross 28°C.)*
4. **`exercise_2`**: NeoPixel keeps tracking temperature while GPIO 48 LED blinks at **2 s** (`< 40%`), **1 s** (`40%–60%`), or **0.5 s** (`> 60%`).
5. **`exercise_3`**: Trigger error (`T=0, H=0`) by pressing **BOOT (`GPIO 0`)**, typing **`e`** in Serial Monitor, or unplugging DHT20 -> NeoPixel blinks **Yellow**, LED stays **steadily ON**, LCD shows `SENSOR ERROR!`. Clear error -> both return to normal.
6. **`exercise_4`**: Serial prints all 5 fresh samples (100 ms apart), average, variation (`max - min`), and `ACCEPTED` / `REJECTED` status against thresholds (`1.0°C`, `3.0%`).
7. **`exercise_5`**: Serial prints `Raw3`, `Med`, `Kalman`, and Kalman Gain `K` every 5 s while LCD and LEDs reflect the smoothed estimate.
