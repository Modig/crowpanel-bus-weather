// Tests for the redraw decision: nothing when unchanged, partial refreshes
// with a periodic full one, full on mode change and after power-up.
#include <unity.h>

#include "app/refresh_policy.h"

using app::decideRefresh;
using app::Refresh;
using app::RefreshState;

void setUp() {}
void tearDown() {}

static void test_first_refresh_is_full() {
    RefreshState s;
    TEST_ASSERT_TRUE(decideRefresh(s, false, false, 10) == Refresh::Full);
    TEST_ASSERT_TRUE(s.hasPrevious);
}

static void test_unchanged_view_is_not_redrawn() {
    RefreshState s{true, 3};
    TEST_ASSERT_TRUE(decideRefresh(s, false, false, 10) == Refresh::None);
    TEST_ASSERT_EQUAL(3, s.partialsSinceFull);
}

static void test_partials_then_full() {
    RefreshState s{true, 0};
    for (int i = 0; i < 3; ++i) {
        TEST_ASSERT_TRUE(decideRefresh(s, true, false, 3) == Refresh::Partial);
    }
    TEST_ASSERT_TRUE(decideRefresh(s, true, false, 3) == Refresh::Full);
    TEST_ASSERT_EQUAL(0, s.partialsSinceFull);
    TEST_ASSERT_TRUE(decideRefresh(s, true, false, 3) == Refresh::Partial);
}

static void test_mode_change_is_full_even_if_view_equal() {
    RefreshState s{true, 1};
    TEST_ASSERT_TRUE(decideRefresh(s, false, true, 10) == Refresh::Full);
    TEST_ASSERT_EQUAL(0, s.partialsSinceFull);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_first_refresh_is_full);
    RUN_TEST(test_unchanged_view_is_not_redrawn);
    RUN_TEST(test_partials_then_full);
    RUN_TEST(test_mode_change_is_full_even_if_view_equal);
    return UNITY_END();
}
