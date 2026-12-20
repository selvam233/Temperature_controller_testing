
#include "unity.h"
#include "mock_fan_driver.h"
#include "mock_sensor_driver.h"
#include "config.h"
#include "status.h"
#include "temp_controller.h"

static temp_controller_t ctrl;
static int16_t s_temps[16];
static size_t s_used;

/* ---------------- Test helpers ---------------- */

static void expect_temp(int16_t value)
{
    s_temps[s_used] = value;

    sensor_driver_read_ExpectAnyArgsAndReturn(STATUS_OK);
    sensor_driver_read_ReturnThruPtr_temp_c(&s_temps[s_used]);

    s_used++;
}

static void expect_sensor_error(void)
{
    sensor_driver_read_ExpectAnyArgsAndReturn(STATUS_ERR_SENSOR);
}

static void expect_fan(fan_state_t state)
{
    fan_driver_set_ExpectAndReturn(state, STATUS_OK);
}

/* Sensor expectation only */
static status_t update_with(int16_t value)
{
    expect_temp(value);
    return temp_controller_update(&ctrl);
}

/* Sensor expectation followed by fan expectation */
static status_t update_with_fan(int16_t value, fan_state_t expected_fan)
{
    expect_temp(value);
    expect_fan(expected_fan);

    return temp_controller_update(&ctrl);
}

/* ---------------- Setup and teardown ---------------- */

void setUp(void)
{
    s_used = 0U;

    expect_fan(FAN_OFF);
    TEST_ASSERT_EQUAL_INT(STATUS_OK, temp_controller_init(&ctrl));
}

void tearDown(void)
{
}

/* ---------------- Initialization ---------------- */

void test_init_null_pointer_returns_error_and_touches_nothing(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_NULL, temp_controller_init(NULL));
}

void test_init_starts_with_fan_off_and_not_in_safe_state(void)
{
    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_FALSE(temp_controller_is_safe_state(&ctrl));
}

void test_init_reports_actuator_failure(void)
{
    temp_controller_t other;

    fan_driver_set_ExpectAndReturn(FAN_OFF, STATUS_ERR_ACTUATOR);

    TEST_ASSERT_EQUAL_INT(STATUS_ERR_ACTUATOR, temp_controller_init(&other));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&other));
}

/* ---------------- Fan ON / OFF thresholds ---------------- */

void test_fan_turns_on_at_30C(void)
{
    TEST_ASSERT_EQUAL_INT(
        STATUS_OK,
        update_with_fan(TEMP_FAN_ON_THRESHOLD_C, FAN_ON)
    );

    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_TRUE(ctrl.has_reading);
    TEST_ASSERT_EQUAL_INT16(30, ctrl.last_temp_c);
}

void test_fan_turns_on_above_30C(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(45, FAN_ON));
    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
}

void test_fan_turns_off_at_25C(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(31, FAN_ON));

    TEST_ASSERT_EQUAL_INT(
        STATUS_OK,
        update_with_fan(TEMP_FAN_OFF_THRESHOLD_C, FAN_OFF)
    );

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
}

void test_fan_turns_off_below_25C(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(31, FAN_ON));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(10, FAN_OFF));

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
}

/* ---------------- Hysteresis / retention ---------------- */

void test_fan_stays_off_inside_band_when_it_was_off(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(29));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(26));

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
}

void test_fan_stays_on_inside_band_when_it_was_on(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(30, FAN_ON));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(29));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(26));

    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
}

void test_full_hysteresis_cycle_toggles_only_at_thresholds(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(24));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(27));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(29));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(30, FAN_ON));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(28));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(26));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(25, FAN_OFF));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(27));

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
}

void test_repeated_identical_updates_command_the_fan_only_once(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(32, FAN_ON));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(32));
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(32));

    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
}

/* ---------------- Valid temperature range ---------------- */

void test_minimum_valid_temperature_is_accepted(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with(TEMP_MIN_VALID_C));

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_FALSE(temp_controller_is_safe_state(&ctrl));
}

void test_maximum_valid_temperature_is_accepted_and_fan_on(void)
{
    TEST_ASSERT_EQUAL_INT(
        STATUS_OK,
        update_with_fan(TEMP_MAX_VALID_C, FAN_ON)
    );

    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_FALSE(temp_controller_is_safe_state(&ctrl));
}

void test_temperature_above_max_is_invalid_fan_off(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(40, FAN_ON));

    TEST_ASSERT_EQUAL_INT(
        STATUS_ERR_RANGE,
        update_with_fan(TEMP_MAX_VALID_C + 1, FAN_OFF)
    );

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));
}

void test_temperature_below_min_is_invalid_fan_off(void)
{
    TEST_ASSERT_EQUAL_INT(
        STATUS_ERR_RANGE,
        update_with_fan(TEMP_MIN_VALID_C - 1, FAN_OFF)
    );

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));
}

/* ---------------- Sensor failure / safe state ---------------- */

void test_sensor_failure_turns_fan_off_and_returns_error(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(35, FAN_ON));

    expect_sensor_error();
    expect_fan(FAN_OFF);

    TEST_ASSERT_EQUAL_INT(STATUS_ERR_SENSOR, temp_controller_update(&ctrl));

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_FALSE(ctrl.has_reading);
}

void test_safe_state_reasserts_fan_off_even_if_already_off(void)
{
    expect_sensor_error();
    expect_fan(FAN_OFF);

    TEST_ASSERT_EQUAL_INT(STATUS_ERR_SENSOR, temp_controller_update(&ctrl));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));
}

void test_controller_recovers_from_safe_state_on_next_valid_reading(void)
{
    expect_sensor_error();
    expect_fan(FAN_OFF);

    (void)temp_controller_update(&ctrl);

    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));

    TEST_ASSERT_EQUAL_INT(STATUS_OK, update_with_fan(33, FAN_ON));

    TEST_ASSERT_FALSE(temp_controller_is_safe_state(&ctrl));
    TEST_ASSERT_EQUAL_INT(FAN_ON, temp_controller_get_fan_state(&ctrl));
}

void test_actuator_failure_enters_safe_state(void)
{
    expect_temp(40);

    fan_driver_set_ExpectAndReturn(FAN_ON, STATUS_ERR_ACTUATOR);
    expect_fan(FAN_OFF);

    TEST_ASSERT_EQUAL_INT(
        STATUS_ERR_ACTUATOR,
        temp_controller_update(&ctrl)
    );

    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));
}

void test_failure_to_command_fan_off_in_safe_state_reports_actuator_error(void)
{
    expect_sensor_error();

    fan_driver_set_ExpectAndReturn(FAN_OFF, STATUS_ERR_ACTUATOR);

    TEST_ASSERT_EQUAL_INT(
        STATUS_ERR_ACTUATOR,
        temp_controller_update(&ctrl)
    );

    TEST_ASSERT_TRUE(temp_controller_is_safe_state(&ctrl));
    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(&ctrl));
}

/* ---------------- NULL handling ---------------- */

void test_update_with_null_controller_returns_error_and_touches_nothing(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_NULL, temp_controller_update(NULL));
}

void test_getters_are_fail_safe_for_null(void)
{
    TEST_ASSERT_EQUAL_INT(FAN_OFF, temp_controller_get_fan_state(NULL));
    TEST_ASSERT_TRUE(temp_controller_is_safe_state(NULL));
}
