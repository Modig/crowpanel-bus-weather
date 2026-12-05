// Tests for mapping deep-sleep wake-up bits to buttons.
#include <unity.h>

#include "app/wake_source.h"
#include "config.h"

using app::Button;

void setUp() {}
void tearDown() {}

namespace {
uint64_t bit(int gpio) {
    return uint64_t{1} << gpio;
}
}  // namespace

static void test_mask_contains_exactly_the_five_buttons() {
    const uint64_t expected = bit(config::pins::kButtonExit) | bit(config::pins::kButtonMenu) |
                              bit(config::pins::kRotaryUp) | bit(config::pins::kRotaryDown) |
                              bit(config::pins::kRotaryPress);
    TEST_ASSERT_TRUE(app::buttonWakeMask() == expected);
    TEST_ASSERT_FALSE(app::buttonWakeMask() & bit(0));  // BOOT is not a wake source
    // ext1 only works on RTC GPIOs (0-21 on the ESP32-S3).
    TEST_ASSERT_EQUAL(0, app::buttonWakeMask() >> 22);
}

static void test_each_button_is_recognised() {
    const struct {
        int gpio;
        Button button;
    } cases[] = {{config::pins::kButtonExit, Button::Exit},
                 {config::pins::kButtonMenu, Button::Menu},
                 {config::pins::kRotaryUp, Button::Up},
                 {config::pins::kRotaryDown, Button::Down},
                 {config::pins::kRotaryPress, Button::Press}};
    for (const auto& c : cases) {
        const auto button = app::buttonFromWakeMask(bit(c.gpio));
        TEST_ASSERT_TRUE(button.has_value());
        TEST_ASSERT_EQUAL(static_cast<int>(c.button), static_cast<int>(*button));
    }
}

static void test_unknown_or_empty_mask() {
    TEST_ASSERT_FALSE(app::buttonFromWakeMask(0).has_value());
    TEST_ASSERT_FALSE(app::buttonFromWakeMask(bit(0) | bit(30)).has_value());
}

static void test_several_bits_pick_first_in_order() {
    const uint64_t mask = bit(config::pins::kRotaryPress) | bit(config::pins::kButtonMenu);
    TEST_ASSERT_EQUAL(static_cast<int>(Button::Menu),
                      static_cast<int>(*app::buttonFromWakeMask(mask)));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_mask_contains_exactly_the_five_buttons);
    RUN_TEST(test_each_button_is_recognised);
    RUN_TEST(test_unknown_or_empty_mask);
    RUN_TEST(test_several_bits_pick_first_in_order);
    return UNITY_END();
}
