// MyAstroDisplay - power management.
//
// BAT_EN (GPIO2) keeps the battery switch closed once PWR has turned it on; low cuts it.
// On USB the board is powered whatever BAT_EN says. Deep sleep keeps BAT_EN frozen high
// (GPIO hold), or the board would switch off instead of sleeping on battery.
// PWR (GPIO5) is an RTC pin: it wakes the chip from deep sleep (ext1, level low).
#include "power.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "board.h"
#include "buttons.h"
#include "display.h"
#include "log.h"
#include "touch.h"

namespace mad {
namespace {

constexpr const char* kTag = "power";
constexpr gpio_num_t kBatEn = static_cast<gpio_num_t>(MAD_PWR_PIN_BAT_EN);
constexpr gpio_num_t kPwrKey = static_cast<gpio_num_t>(MAD_BTN_PIN_PWR);
// After cutting BAT_EN, how long to wait for the power to drop before concluding USB.
constexpr uint32_t kOffGraceMs = 1000;

void wait_power_key_released() {
    while (button_power_pressed()) {
        delay(10);
    }
    delay(50);  // Past the contact bounce, or the bounce wakes the chip at once.
}

}  // namespace

void power_init() {
    // Set the level first, then release a hold left by deep sleep: no glitch on the switch.
    pinMode(MAD_PWR_PIN_BAT_EN, OUTPUT);
    digitalWrite(MAD_PWR_PIN_BAT_EN, HIGH);
    gpio_hold_dis(kBatEn);
    gpio_deep_sleep_hold_dis();
    // Deep sleep turned PWR into an RTC pin; hand it back to the digital GPIO matrix.
    rtc_gpio_deinit(kPwrKey);

    const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    MAD_LOGI(kTag, "start: %s",
             cause == ESP_SLEEP_WAKEUP_EXT1 ? "woken up by PWR" : "power-on or reset");
}

void power_sleep() {
    MAD_LOGI(kTag, "sleeping until PWR is pressed");
    display_sleep();
    touch_sleep();
    wait_power_key_released();

    gpio_hold_en(kBatEn);
    gpio_deep_sleep_hold_en();

    rtc_gpio_pullup_en(kPwrKey);
    rtc_gpio_pulldown_dis(kPwrKey);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // Keeps the pull-up.
    esp_sleep_enable_ext1_wakeup_io(1ULL << MAD_BTN_PIN_PWR, ESP_EXT1_WAKEUP_ANY_LOW);
    esp_deep_sleep_start();
}

void power_off() {
    MAD_LOGI(kTag, "power off");
    display_sleep();
    touch_sleep();
    gpio_hold_dis(kBatEn);
    digitalWrite(MAD_PWR_PIN_BAT_EN, LOW);
    // On battery the power drops here, at the latest once PWR is released.
    wait_power_key_released();
    delay(kOffGraceMs);

    MAD_LOGI(kTag, "still powered (USB): sleeping instead");
    digitalWrite(MAD_PWR_PIN_BAT_EN, HIGH);
    power_sleep();
}

}  // namespace mad
