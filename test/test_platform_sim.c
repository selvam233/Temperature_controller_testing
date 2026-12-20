
#include "unity.h"
#include "fan_driver.h"
#include "fan_sim.h"
#include "sensor_driver.h"
#include "sensor_sim.h"
#include "status.h"

void setUp(void)
{
    sensor_sim_reset();
    fan_sim_reset();
}

void tearDown(void) {}

void test_sensor_sim_rejects_null_pointer(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_NULL, sensor_sim_read(NULL));
}

void test_sensor_driver_rejects_null_pointer(void)
{
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_NULL, sensor_driver_read(NULL));
}

void test_sensor_script_contains_failure_and_out_of_range_samples(void)
{
    size_t i;
    int failures = 0;
    int out_of_range = 0;

    for (i = 0U; i < sensor_sim_count(); i++) {
        int16_t t = 0;
        status_t st = sensor_driver_read(&t);
        if (st != STATUS_OK) {
            failures++;
        } else if ((t < -40) || (t > 125)) {
            out_of_range++;
        }
    }
    TEST_ASSERT_GREATER_OR_EQUAL_INT(1, failures);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(1, out_of_range);
}

void test_sensor_failure_leaves_output_untouched(void)
{
    size_t i;
    int16_t t = 1234;

    for (i = 0U; i < sensor_sim_count(); i++) {
        int16_t probe = 1234;
        if (sensor_driver_read(&probe) == STATUS_ERR_SENSOR) {
            TEST_ASSERT_EQUAL_INT16(1234, probe);
            t = probe;
        }
    }
    TEST_ASSERT_EQUAL_INT16(1234, t);   /* at least one failure was seen */
}

void test_exhausted_script_reports_sensor_error_until_reset(void)
{
    size_t i;
    int16_t t = 0;

    for (i = 0U; i < sensor_sim_count(); i++) {
        (void)sensor_sim_read(&t);
    }
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_SENSOR, sensor_sim_read(&t));
    sensor_sim_reset();
    TEST_ASSERT_EQUAL_INT(STATUS_OK, sensor_sim_read(&t));
    TEST_ASSERT_EQUAL_INT16(22, t);
}

void test_fan_driver_commands_the_simulated_fan(void)
{
    TEST_ASSERT_FALSE(fan_sim_is_on());
    TEST_ASSERT_EQUAL_INT(STATUS_OK, fan_driver_set(FAN_ON));
    TEST_ASSERT_TRUE(fan_sim_is_on());
    TEST_ASSERT_EQUAL_INT(STATUS_OK, fan_driver_set(FAN_OFF));
    TEST_ASSERT_FALSE(fan_sim_is_on());
}

void test_fan_driver_rejects_invalid_state_without_touching_fan(void)
{
    (void)fan_driver_set(FAN_ON);
    TEST_ASSERT_EQUAL_INT(STATUS_ERR_PARAM, fan_driver_set((fan_state_t)7));
    TEST_ASSERT_TRUE(fan_sim_is_on());
}
