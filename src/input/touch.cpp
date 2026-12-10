// MyAstroDisplay - CST816 touch driver (I2C), polled by LVGL.
//
// Register map, I2C address and auto-sleep handling from SensorLib (github.com/lewisxhe/SensorLib,
// src/touch/TouchDrvCST816.*, the library Waveshare's Arduino demos use). Auto-sleep is turned
// off so the controller always answers a poll; a frame of 0x00 or 0xFF fingers means no touch.
#include "touch.h"

#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>

#include "board.h"
#include "display.h"
#include "display_settings.h"
#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "touch";
constexpr uint8_t kAddress = MAD_TOUCH_I2C_ADDR;
constexpr uint8_t kRegStatus = 0x00;  // Gesture, finger count, X high/low, Y high/low follow.
constexpr uint8_t kRegChipId = 0xA7;
constexpr uint8_t kRegSleep = 0xE5;
constexpr uint8_t kRegDisableAutoSleep = 0xFE;
constexpr uint32_t kI2cHz = 400000;

bool read_registers(uint8_t reg, uint8_t* buffer, uint8_t length) {
    Wire.beginTransmission(kAddress);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    if (Wire.requestFrom(kAddress, length) != length) {
        return false;
    }
    for (uint8_t i = 0; i < length; ++i) {
        buffer[i] = static_cast<uint8_t>(Wire.read());
    }
    return true;
}

bool write_register(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(kAddress);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

void reset_controller() {
    pinMode(MAD_TOUCH_PIN_RST, OUTPUT);
    digitalWrite(MAD_TOUCH_PIN_RST, LOW);
    delay(10);
    digitalWrite(MAD_TOUCH_PIN_RST, HIGH);
    delay(50);
}

void read_pointer(lv_indev_t*, lv_indev_data_t* data) {
    static lv_point_t last = {0, 0};
    uint8_t frame[7];
    data->state = LV_INDEV_STATE_RELEASED;
    if (read_registers(kRegStatus, frame, sizeof(frame))) {
        const uint8_t fingers = frame[2] & 0x0F;
        if (frame[2] != 0xFF && fingers == 1) {
            int x = LV_CLAMP(0, ((frame[3] & 0x0F) << 8) | frame[4], MAD_LCD_WIDTH - 1);
            int y = LV_CLAMP(0, ((frame[5] & 0x0F) << 8) | frame[6], MAD_LCD_HEIGHT - 1);
            // Touch turns with the picture.
            touch_to_picture(display_rotation(), MAD_LCD_WIDTH, MAD_LCD_HEIGHT, x, y);
            last.x = x;
            last.y = y;
            data->state = LV_INDEV_STATE_PRESSED;
        }
    }
    data->point = last;
}

}  // namespace

bool touch_init() {
    Wire.begin(MAD_I2C_PIN_SDA, MAD_I2C_PIN_SCL, kI2cHz);
    reset_controller();

    uint8_t chip_id = 0;
    if (!read_registers(kRegChipId, &chip_id, 1)) {
        MAD_LOGW(kTag, "CST816 not answering at 0x%02X, touch disabled", kAddress);
        return false;
    }
    if (!write_register(kRegDisableAutoSleep, 0x01)) {
        MAD_LOGW(kTag, "cannot disable CST816 auto-sleep");
    }

    lv_indev_t* indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, read_pointer);
    MAD_LOGI(kTag, "CST816 ready (chip id 0x%02X)", chip_id);
    return true;
}

void touch_sleep() {
    write_register(kRegSleep, 0x03);
}

}  // namespace mad
