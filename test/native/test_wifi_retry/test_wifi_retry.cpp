// Tests for include/wifi_retry.h: when the firmware asks the lost Wi-Fi network again.
#include <unity.h>

#include "wifi_retry.h"

using mad::WifiRetry;

namespace {

constexpr uint32_t kEvery = WifiRetry::kRetryMs;

}  // namespace

void setUp() {}
void tearDown() {}

// A connected screen never asks again.
void test_connected_never_retries() {
    WifiRetry retry;
    TEST_ASSERT_FALSE(retry.due(true, false, 0));
    TEST_ASSERT_FALSE(retry.due(true, false, 10 * kEvery));
}

// The core's own reconnect gets a full wait first; then one attempt per wait.
void test_lost_network_retries_after_each_wait() {
    WifiRetry retry;
    TEST_ASSERT_FALSE(retry.due(false, false, 1000));
    TEST_ASSERT_FALSE(retry.due(false, false, 1000 + kEvery - 1));
    TEST_ASSERT_TRUE(retry.due(false, false, 1000 + kEvery));
    TEST_ASSERT_FALSE(retry.due(false, false, 1000 + kEvery + 1));
    TEST_ASSERT_TRUE(retry.due(false, false, 1000 + 2 * kEvery));
}

// Asking keeps going for as long as the network stays away: a router down for hours.
void test_keeps_retrying_for_hours() {
    WifiRetry retry;
    retry.due(false, false, 0);
    int attempts = 0;
    for (uint32_t t = 0; t <= 3u * 3600 * 1000; t += 1000) {
        attempts += retry.due(false, false, t) ? 1 : 0;
    }
    TEST_ASSERT_EQUAL(3 * 3600 * 1000 / kEvery, attempts);
}

// No attempt while a phone is on the portal; a full wait once it leaves.
void test_phone_on_portal_holds_attempts() {
    WifiRetry retry;
    retry.due(false, false, 0);
    TEST_ASSERT_FALSE(retry.due(false, true, kEvery));
    TEST_ASSERT_FALSE(retry.due(false, true, 5 * kEvery));
    TEST_ASSERT_FALSE(retry.due(false, false, 5 * kEvery + 1));
    TEST_ASSERT_FALSE(retry.due(false, false, 6 * kEvery - 1));
    TEST_ASSERT_TRUE(retry.due(false, false, 6 * kEvery));
}

// A new loss after a reconnection waits a full period again, not the old one.
void test_new_loss_starts_a_new_wait() {
    WifiRetry retry;
    retry.due(false, false, 0);
    TEST_ASSERT_TRUE(retry.due(false, false, kEvery));
    TEST_ASSERT_FALSE(retry.due(true, false, kEvery + 5000));
    TEST_ASSERT_FALSE(retry.due(false, false, 10 * kEvery));
    TEST_ASSERT_FALSE(retry.due(false, false, 11 * kEvery - 1));
    TEST_ASSERT_TRUE(retry.due(false, false, 11 * kEvery));
}

// The millisecond counter wraps after 49 days; the waits still hold across it.
void test_survives_the_counter_wrap() {
    WifiRetry retry;
    const uint32_t start = 0xFFFFFFFFu - 1000;
    retry.due(false, false, start);
    TEST_ASSERT_FALSE(retry.due(false, false, start + kEvery - 1));
    TEST_ASSERT_TRUE(retry.due(false, false, start + kEvery));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_connected_never_retries);
    RUN_TEST(test_lost_network_retries_after_each_wait);
    RUN_TEST(test_keeps_retrying_for_hours);
    RUN_TEST(test_phone_on_portal_holds_attempts);
    RUN_TEST(test_new_loss_starts_a_new_wait);
    RUN_TEST(test_survives_the_counter_wrap);
    return UNITY_END();
}
