# Hardware

MyAstroDisplay runs on the **Waveshare ESP32-S3-Touch-LCD-1.54**: ESP32-S3R8 (8 MB octal PSRAM),
16 MB flash, 1.54" 240x240 IPS LCD (ST7789, SPI), CST816 capacitive touch, QMI8658 6-axis IMU,
ES8311 codec and ES7210 microphone ADC, microSD slot, three buttons (BOOT, PLUS, PWR), USB-C, and
an MX1.25 connector for an optional LiPo battery (ETA6098 charger).

The pin constants live in [`include/board.h`](../include/board.h); this page says where each value
comes from. No pin is guessed: a value without a source below does not belong in `board.h`.

## Sources

Read in December 2026. Waveshare's demo repository was at commit `cf676aa`.

| Tag | Source |
|---|---|
| [S] | Schematic, `ESP32-S3-LCD-1.54-Schematic.pdf` on files.waveshare.com (wiki ESP32-S3-Touch-LCD-1.54). Its GPIO table gives the "Other" column: IO0 KEY_MINUS, IO1 BAT_ADC, IO2 BAT_EN, IO3 CHG_STAT, IO4 KEY_PLUS, IO5 KEY_PWR. |
| [B] | ESP-IDF BSP in [waveshareteam/ESP32-S3-Touch-LCD-1.54](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.54), `examples/ESP32-S3-Touch-LCD-1.54-demo/ESP-IDF-5.5.1/01_factory/components/esp_bsp/`: `bsp_display.h/.c`, `bsp_i2c.h`, `bsp_touch.h`, `bsp_qmi8658.h`, `bsp_power_manager.c`. |
| [A] | Arduino demos in the same repository, `examples/ESP32-S3-Touch-LCD-1.54-demo/Arduino-3.2.0/examples/`: `09_lvgl_arduino_v9.ino` (LCD and touch), `02_button_example.ino` (buttons). |
| [L] | [SensorLib](https://github.com/lewisxhe/SensorLib) (used by [A]), `src/touch/TouchDrvCST816.*`: CST816 address and registers. |

## Pins

| Function | GPIO | Notes | Source |
|---|---|---|---|
| LCD MOSI / SCLK | 39 / 38 | SPI2, mode 3, 40 MHz, no MISO | [B][A] |
| LCD CS / DC / RST | 21 / 45 / 40 | | [B][A] |
| LCD backlight | 46 | LEDC PWM, active high (5 kHz, 10 bit in [B]) | [B] |
| I2C SDA / SCL | 42 / 41 | Shared: touch, IMU (0x6B), codec | [B][A] |
| Touch INT / RST | 48 / 47 | CST816 at 0x15 | [B][A][L] |
| BOOT (KEY_MINUS) | 0 | Active low; strap pin, so it is free only once the firmware runs | [S][A] |
| PLUS | 4 | Active low | [S][A] |
| PWR (KEY_PWR) | 5 | Active low; RTC pin, wakes the chip from deep sleep | [S][A] |
| BAT_EN | 2 | High keeps the battery switch closed; low cuts it | [S][B] |
| CHG_STAT | 3 | Low while charging (pull-up) | [S][B] |
| BAT_ADC | 1 | ADC1 channel 0, divider: battery voltage = reading x 3 | [S][B] |

Display setup [B]: ST7789, RGB element order, colors inverted, no gap, no rotation. [A] creates the
panel with the IPS flag set, which is the same inversion.

Rotation is done by the panel (MADCTL swap and mirror). The controller's RAM is 240x320 for the
240x240 glass, so mirroring the rows needs an 80-row gap (on y at 180 degrees, on x at 270).
The four orientations and the touch mapping were checked on the board on 2026-12-09.

## Power

From the schematic [S] and Waveshare's power manager [B]:

- **USB-C** feeds the system rail (VSYS) through a Schottky diode: on USB the board is always
  powered, whatever BAT_EN says.
- **Battery**: pressing PWR closes the battery switch (P-MOSFETs Q2/Q3, driven by transistor T1).
  The firmware must then hold **BAT_EN high** to keep it closed; driving it low opens it, and the
  board switches off once PWR is released. [B] sets BAT_EN high at start and low to power off.
- **Deep sleep**: BAT_EN must stay high while the chip sleeps, so the firmware freezes it
  (`gpio_hold_en` + `gpio_deep_sleep_hold_en`). Without the hold, "sleep" on battery is "off".
- **Battery presence** is not reliably detectable: with USB connected, the ETA6098 charger drives
  its battery pin even without a battery, so BAT_ADC alone proves nothing. The firmware does not
  need it (see [ADR 0002](adr/0002-pwr-button.md)).

## To measure on the board

The firmware works without these, but the documentation should hold the numbers once measured:

- Deep-sleep current on battery, backlight pin level during sleep (GPIO46 is not held).
- BAT_ADC and CHG_STAT readings with and without a battery, on USB and on battery.
- Whether the PWR key alone keeps the board powered while held (the power-off path waits for its
  release either way).
