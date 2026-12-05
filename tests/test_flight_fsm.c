#include "flight_fsm.h"
#include "test_framework.h"

#include <string.h>

static FlightFsm new_fsm(void)
{
    FlightConfig config;
    FlightFsm fsm;
    flight_config_default(&config);
    flight_fsm_init(&fsm, &config);
    return fsm;
}

static FlightInputs inputs(float altitude, float battery, bool link_ok)
{
    FlightInputs in = {altitude, battery, link_ok};
    return in;
}

/* Bring a new state machine to CRUISE. */
static FlightFsm cruising_fsm(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs ground = inputs(0.0f, 90.0f, true);
    FlightInputs high = inputs(100.0f, 90.0f, true);
    flight_fsm_command(&fsm, CMD_ARM, &ground);
    flight_fsm_command(&fsm, CMD_TAKEOFF, &ground);
    flight_fsm_update(&fsm, &high, 0.1f);
    return fsm;
}

static void test_starts_idle(void)
{
    FlightFsm fsm = new_fsm();
    CHECK(fsm.state == FLIGHT_IDLE);
    CHECK(fsm.failsafe_reason == FS_NONE);
}

static void test_arm_requires_enough_battery(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs weak = inputs(0.0f, 25.0f, true);
    FlightInputs good = inputs(0.0f, 80.0f, true);
    CHECK(!flight_fsm_command(&fsm, CMD_ARM, &weak));
    CHECK(fsm.state == FLIGHT_IDLE);
    CHECK(flight_fsm_command(&fsm, CMD_ARM, &good));
    CHECK(fsm.state == FLIGHT_ARMED);
}

static void test_cannot_take_off_without_arming(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs ground = inputs(0.0f, 90.0f, true);
    CHECK(!flight_fsm_command(&fsm, CMD_TAKEOFF, &ground));
    CHECK(fsm.state == FLIGHT_IDLE);
}

static void test_disarm_only_from_armed(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs ground = inputs(0.0f, 90.0f, true);
    CHECK(!flight_fsm_command(&fsm, CMD_DISARM, &ground));   /* idle */
    flight_fsm_command(&fsm, CMD_ARM, &ground);
    CHECK(flight_fsm_command(&fsm, CMD_DISARM, &ground));
    CHECK(fsm.state == FLIGHT_IDLE);
}

static void test_takeoff_becomes_cruise_at_altitude(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs ground = inputs(0.0f, 90.0f, true);
    FlightInputs climbing = inputs(60.0f, 90.0f, true);
    FlightInputs high = inputs(100.0f, 90.0f, true);
    flight_fsm_command(&fsm, CMD_ARM, &ground);
    flight_fsm_command(&fsm, CMD_TAKEOFF, &ground);
    CHECK(fsm.state == FLIGHT_TAKEOFF);
    flight_fsm_update(&fsm, &climbing, 0.1f);
    CHECK(fsm.state == FLIGHT_TAKEOFF);
    flight_fsm_update(&fsm, &high, 0.1f);
    CHECK(fsm.state == FLIGHT_CRUISE);
}

static void test_land_command_and_touchdown(void)
{
    FlightFsm fsm = cruising_fsm();
    FlightInputs air = inputs(50.0f, 80.0f, true);
    FlightInputs ground = inputs(0.2f, 80.0f, true);
    CHECK(flight_fsm_command(&fsm, CMD_LAND, &air));
    CHECK(fsm.state == FLIGHT_LANDING);
    flight_fsm_update(&fsm, &air, 0.1f);
    CHECK(fsm.state == FLIGHT_LANDING);
    flight_fsm_update(&fsm, &ground, 0.1f);
    CHECK(fsm.state == FLIGHT_IDLE);
}

static void test_land_command_ignored_on_ground(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs ground = inputs(0.0f, 90.0f, true);
    CHECK(!flight_fsm_command(&fsm, CMD_LAND, &ground));
}

static void test_low_battery_triggers_failsafe(void)
{
    FlightFsm fsm = cruising_fsm();
    FlightInputs weak = inputs(100.0f, 19.0f, true);
    flight_fsm_update(&fsm, &weak, 0.1f);
    CHECK(fsm.state == FLIGHT_FAILSAFE);
    CHECK(fsm.failsafe_reason == FS_LOW_BATTERY);
}

static void test_link_loss_triggers_failsafe_after_timeout(void)
{
    FlightFsm fsm = cruising_fsm();
    FlightInputs lost = inputs(100.0f, 90.0f, false);
    for (int i = 0; i < 29; i++) {            /* 2.9 s */
        flight_fsm_update(&fsm, &lost, 0.1f);
    }
    CHECK(fsm.state == FLIGHT_CRUISE);
    flight_fsm_update(&fsm, &lost, 0.1f);     /* reaches 3.0 s */
    flight_fsm_update(&fsm, &lost, 0.1f);
    CHECK(fsm.state == FLIGHT_FAILSAFE);
    CHECK(fsm.failsafe_reason == FS_LINK_LOST);
}

static void test_short_link_drop_is_tolerated(void)
{
    FlightFsm fsm = cruising_fsm();
    FlightInputs lost = inputs(100.0f, 90.0f, false);
    FlightInputs ok = inputs(100.0f, 90.0f, true);
    for (int i = 0; i < 20; i++) {            /* 2 s without link */
        flight_fsm_update(&fsm, &lost, 0.1f);
    }
    flight_fsm_update(&fsm, &ok, 0.1f);        /* link is back: timer resets */
    for (int i = 0; i < 20; i++) {            /* another 2 s without link */
        flight_fsm_update(&fsm, &lost, 0.1f);
    }
    CHECK(fsm.state == FLIGHT_CRUISE);
}

static void test_failsafe_lands_and_ignores_commands(void)
{
    FlightFsm fsm = cruising_fsm();
    FlightInputs weak = inputs(100.0f, 10.0f, true);
    FlightInputs descending = inputs(40.0f, 10.0f, true);
    FlightInputs ground = inputs(0.1f, 10.0f, true);
    flight_fsm_update(&fsm, &weak, 0.1f);
    CHECK(fsm.state == FLIGHT_FAILSAFE);
    CHECK(!flight_fsm_command(&fsm, CMD_TAKEOFF, &descending));
    CHECK(!flight_fsm_command(&fsm, CMD_LAND, &descending));
    flight_fsm_update(&fsm, &descending, 0.1f);
    CHECK(fsm.state == FLIGHT_FAILSAFE);
    flight_fsm_update(&fsm, &ground, 0.1f);
    CHECK(fsm.state == FLIGHT_IDLE);
}

static void test_link_loss_on_the_ground_does_not_matter(void)
{
    FlightFsm fsm = new_fsm();
    FlightInputs lost = inputs(0.0f, 90.0f, false);
    for (int i = 0; i < 100; i++) {
        flight_fsm_update(&fsm, &lost, 0.1f);
    }
    CHECK(fsm.state == FLIGHT_IDLE);
}

static void test_names(void)
{
    CHECK(strcmp(flight_state_name(FLIGHT_CRUISE), "CRUISE") == 0);
    CHECK(strcmp(flight_state_name(FLIGHT_FAILSAFE), "FAILSAFE") == 0);
    CHECK(strcmp(flight_failsafe_name(FS_LINK_LOST), "LINK_LOST") == 0);
}

void run_flight_fsm_tests(void)
{
    RUN_TEST(test_starts_idle);
    RUN_TEST(test_arm_requires_enough_battery);
    RUN_TEST(test_cannot_take_off_without_arming);
    RUN_TEST(test_disarm_only_from_armed);
    RUN_TEST(test_takeoff_becomes_cruise_at_altitude);
    RUN_TEST(test_land_command_and_touchdown);
    RUN_TEST(test_land_command_ignored_on_ground);
    RUN_TEST(test_low_battery_triggers_failsafe);
    RUN_TEST(test_link_loss_triggers_failsafe_after_timeout);
    RUN_TEST(test_short_link_drop_is_tolerated);
    RUN_TEST(test_failsafe_lands_and_ignores_commands);
    RUN_TEST(test_link_loss_on_the_ground_does_not_matter);
    RUN_TEST(test_names);
}
