// MyAstroDisplay - pin assignments of the Waveshare ESP32-S3-Touch-LCD-1.54.
//
// Every value cites its source: [S] schematic, [B] Waveshare ESP-IDF BSP, [A] Waveshare Arduino
// demos, [L] SensorLib. The sources, the power circuit and what remains to measure are in
// docs/hardware.md.
#pragma once

// LCD: ST7789, 240x240 IPS, 4-wire SPI on SPI2 [B][A].
#define MAD_LCD_PIN_MOSI 39
#define MAD_LCD_PIN_SCLK 38
#define MAD_LCD_PIN_CS 21
#define MAD_LCD_PIN_DC 45
#define MAD_LCD_PIN_RST 40
#define MAD_LCD_PIN_BL 46                  // Backlight, LEDC PWM, active high [B].
#define MAD_LCD_SPI_HZ (40 * 1000 * 1000)  // [B]
#define MAD_LCD_SPI_MODE 3                 // [B]
#define MAD_LCD_WIDTH 240
#define MAD_LCD_HEIGHT 240
// RGB element order, colors inverted, no gap, no rotation [B]; IPS flag true in [A].

// Shared I2C bus: CST816 touch, QMI8658 IMU (0x6B), ES8311 codec [B].
#define MAD_I2C_PIN_SDA 42
#define MAD_I2C_PIN_SCL 41
#define MAD_TOUCH_PIN_INT 48
#define MAD_TOUCH_PIN_RST 47
#define MAD_TOUCH_I2C_ADDR 0x15  // [L]
#define MAD_IMU_I2C_ADDR 0x6B

// Buttons, active low [S][A]. KEY_MINUS is the BOOT strap pin.
#define MAD_BTN_PIN_MINUS 0
#define MAD_BTN_PIN_PLUS 4
#define MAD_BTN_PIN_PWR 5

// Power [S][B]: BAT_EN must be driven high at boot to stay on when running on battery.
#define MAD_PWR_PIN_BAT_EN 2
#define MAD_PWR_PIN_CHG_STAT 3  // Low while charging.
#define MAD_PWR_PIN_BAT_ADC 1   // ADC1 channel 0, divider: reading x 3.
