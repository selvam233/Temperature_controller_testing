#include "unity.h"
#include <string.h>
#include "status.h"

void setUp(void) {}
void tearDown(void) {}

void test_every_status_has_a_distinct_name(void)
{
    TEST_ASSERT_EQUAL_STRING("OK",           status_to_string(STATUS_OK));
    TEST_ASSERT_EQUAL_STRING("ERR_NULL",     status_to_string(STATUS_ERR_NULL));
    TEST_ASSERT_EQUAL_STRING("ERR_PARAM",    status_to_string(STATUS_ERR_PARAM));
    TEST_ASSERT_EQUAL_STRING("ERR_SENSOR",   status_to_string(STATUS_ERR_SENSOR));
    TEST_ASSERT_EQUAL_STRING("ERR_RANGE",    status_to_string(STATUS_ERR_RANGE));
    TEST_ASSERT_EQUAL_STRING("ERR_ACTUATOR", status_to_string(STATUS_ERR_ACTUATOR));
}

void test_unknown_status_value_never_returns_null(void)
{
    const char *text = status_to_string((status_t)99);
    TEST_ASSERT_NOT_NULL(text);
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", text);
}
