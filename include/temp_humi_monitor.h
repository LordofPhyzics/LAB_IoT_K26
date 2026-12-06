#ifndef __TEMP_HUMI_MONITOR__
#define __TEMP_HUMI_MONITOR__

#include <Arduino.h>
#include "LiquidCrystal_I2C.h"
#include "DHT20.h"
#include "global.h"

uint8_t detect_lcd_address();
void temp_humi_monitor(void *pvParameters);

#endif // __TEMP_HUMI_MONITOR__
