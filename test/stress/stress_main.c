/*
 * Stress harness (NOT a Ceedling test: no "test_" prefix, so Ceedling ignores it).
 *
 * Links the REAL temp_controller.c against tiny fake drivers defined here and
 * drives it with 200k pseudo-random cycles, comparing it with an independent
 * reference model of the requirements. Built by `make sanitize`, so ASan/UBSan
 * watch the controller while it is hammered.
 */
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "sensor_driver.h"
#include "temp_controller.h"

static int16_t  g_temp;
static status_t g_read_status;
static status_t g_fan_status;
static fan_state_t g_last_cmd;

status_t sensor_driver_read(int16_t *temp_c)
{
    if (temp_c == NULL) { return STATUS_ERR_NULL; }
    if (g_read_status == STATUS_OK) { *temp_c = g_temp; }
    return g_read_status;
}

status_t fan_driver_set(fan_state_t state)
{
    g_last_cmd = state;
    return g_fan_status;
}

static int g_failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { \
    (void)printf("FAIL line %d: %s\n", __LINE__, (msg)); g_failures++; } } while (0)

int main(void)
{
    temp_controller_t ctrl;
    fan_state_t model = FAN_OFF;
    uint32_t seed = 12345u;
    uint32_t i;

    g_read_status = STATUS_OK;
    g_fan_status = STATUS_OK;
    CHECK(temp_controller_init(&ctrl) == STATUS_OK, "init");

    /* NULL-pointer handling must be safe and report errors */
    CHECK(temp_controller_init(NULL) == STATUS_ERR_NULL, "init NULL");
    CHECK(temp_controller_update(NULL) == STATUS_ERR_NULL, "update NULL");
    CHECK(temp_controller_get_fan_state(NULL) == FAN_OFF, "get_fan NULL");
    CHECK(temp_controller_is_safe_state(NULL), "safe NULL");

    for (i = 0U; i < 200000U; i++) {
        status_t result;
        int16_t t;
        int sensor_ok;
        int in_range;

        seed = (seed * 1664525u) + 1013904223u;
        t = (int16_t)((int32_t)((seed >> 16) % 400u) - 200);   /* -200..199 */
        sensor_ok = (((seed >> 8) % 20u) != 0u);               /* ~5 % failures */

        g_temp = t;
        g_read_status = sensor_ok ? STATUS_OK : STATUS_ERR_SENSOR;
        in_range = (t >= TEMP_MIN_VALID_C) && (t <= TEMP_MAX_VALID_C);

        /* independent reference model */
        if (!sensor_ok || !in_range) {
            model = FAN_OFF;
        } else if (t >= TEMP_FAN_ON_THRESHOLD_C) {
            model = FAN_ON;
        } else if (t <= TEMP_FAN_OFF_THRESHOLD_C) {
            model = FAN_OFF;
        } else {
            /* retain */
        }

        result = temp_controller_update(&ctrl);

        CHECK(temp_controller_get_fan_state(&ctrl) == model, "fan state != model");
        CHECK(g_last_cmd == model, "last commanded state != model");
        if (!sensor_ok) {
            CHECK(result == STATUS_ERR_SENSOR, "expected ERR_SENSOR");
        } else if (!in_range) {
            CHECK(result == STATUS_ERR_RANGE, "expected ERR_RANGE");
        } else {
            CHECK(result == STATUS_OK, "expected OK");
        }
        CHECK(temp_controller_is_safe_state(&ctrl) == (!sensor_ok || !in_range),
              "safe-state flag");
        if (g_failures > 20) { break; }
    }

    (void)printf("stress: %s (%d failed checks)\n",
                 (g_failures == 0) ? "PASS" : "FAIL", g_failures);
    return (g_failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
