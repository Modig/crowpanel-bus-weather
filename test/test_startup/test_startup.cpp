// Tests for the start-up decision (Wi-Fi setup portal or normal cycle) and
// the setup screens' texts.
#include <unity.h>

#include <string>

#include "app/startup.h"
#include "config.h"
#include "ui/view_builder.h"

using app::decideStartup;
using app::StartupAction;

void setUp() {}
void tearDown() {}

static void test_normal_start_runs_cycle() {
    TEST_ASSERT_TRUE(decideStartup(false, true) == StartupAction::RunCycle);
}

static void test_exit_held_opens_portal() {
    TEST_ASSERT_TRUE(decideStartup(true, true) == StartupAction::Provision);
}

static void test_first_boot_without_credentials_opens_portal() {
    TEST_ASSERT_TRUE(decideStartup(false, false) == StartupAction::Provision);
    TEST_ASSERT_TRUE(decideStartup(true, false) == StartupAction::Provision);
}

static void test_provisioning_text_matches_access_point() {
    const ui::MessageView view = ui::buildProvisioningView();
    TEST_ASSERT_NOT_EQUAL(std::string::npos,
                          view.body.find(config::provisioning::kAccessPointName));
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.body.find("192.168.4.1"));
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.body.find("öppna"));
    // The note must state the configured timeout.
    const std::string minutes =
        std::to_string(config::provisioning::kPortalTimeoutSeconds / 60) + " minuter";
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.body.find(minutes));
}

static void test_no_wifi_text_explains_how_to_retry() {
    const ui::MessageView view = ui::buildNoWifiView();
    TEST_ASSERT_EQUAL_STRING("Wi-Fi saknas", view.title.c_str());
    const std::string seconds =
        std::to_string(config::provisioning::kHoldToProvisionMs / 1000) + " sekunder";
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.body.find("EXIT"));
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.body.find(seconds));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_normal_start_runs_cycle);
    RUN_TEST(test_exit_held_opens_portal);
    RUN_TEST(test_first_boot_without_credentials_opens_portal);
    RUN_TEST(test_provisioning_text_matches_access_point);
    RUN_TEST(test_no_wifi_text_explains_how_to_retry);
    return UNITY_END();
}
