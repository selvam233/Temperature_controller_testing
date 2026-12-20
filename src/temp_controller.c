#include <stddef.h>
#include "temp_controller.h"
#include "config.h"
#include "sensor_driver.h"

_Static_assert(TEMP_FAN_OFF_THRESHOLD_C < TEMP_FAN_ON_THRESHOLD_C,
               "hysteresis band must be positive");
_Static_assert(TEMP_MIN_VALID_C < TEMP_FAN_OFF_THRESHOLD_C,
               "min valid must be below the OFF threshold");
_Static_assert(TEMP_FAN_ON_THRESHOLD_C < TEMP_MAX_VALID_C,
               "ON threshold must be below max valid");

/* Force the fan OFF, remember we are in the safe state and report `cause`.
 * The OFF command is always (re)issued, even if we believe the fan is off. */
static status_t enter_safe_state(temp_controller_t *ctrl, status_t cause)
{
    status_t result = cause;

    ctrl->in_safe_state = true;
    ctrl->fan_state = FAN_OFF;
    if (fan_driver_set(FAN_OFF) != STATUS_OK) {
        result = STATUS_ERR_ACTUATOR;   /* worse than the original cause */
    }
    return result;
}

status_t temp_controller_init(temp_controller_t *ctrl)
{
    status_t result = STATUS_ERR_NULL;

    if (ctrl != NULL) {
        ctrl->fan_state = FAN_OFF;
        ctrl->in_safe_state = false;
        ctrl->has_reading = false;
        ctrl->last_temp_c = 0;
        result = fan_driver_set(FAN_OFF);
        if (result != STATUS_OK) {
            ctrl->in_safe_state = true;
            result = STATUS_ERR_ACTUATOR;
        }
    }
    return result;
}

status_t temp_controller_update(temp_controller_t *ctrl)
{
    int16_t     temp_c = 0;
    fan_state_t desired;

    if (ctrl == NULL) {
        return STATUS_ERR_NULL;         /* nothing we can safely touch */
    }

    if (sensor_driver_read(&temp_c) != STATUS_OK) {
        ctrl->has_reading = false;
        return enter_safe_state(ctrl, STATUS_ERR_SENSOR);
    }

    ctrl->has_reading = true;
    ctrl->last_temp_c = temp_c;

    if ((temp_c < TEMP_MIN_VALID_C) || (temp_c > TEMP_MAX_VALID_C)) {
        return enter_safe_state(ctrl, STATUS_ERR_RANGE);
    }

    ctrl->in_safe_state = false;        /* valid reading: leave safe state */

    desired = ctrl->fan_state;          /* between thresholds: retain */
    if (temp_c >= TEMP_FAN_ON_THRESHOLD_C) {
        desired = FAN_ON;
    } else if (temp_c <= TEMP_FAN_OFF_THRESHOLD_C) {
        desired = FAN_OFF;
    } else {
        /* hysteresis band: keep previous state */
    }

    if (desired != ctrl->fan_state) {   /* only touch hardware on a change */
        if (fan_driver_set(desired) != STATUS_OK) {
            return enter_safe_state(ctrl, STATUS_ERR_ACTUATOR);
        }
        ctrl->fan_state = desired;
    }
    return STATUS_OK;
}

fan_state_t temp_controller_get_fan_state(const temp_controller_t *ctrl)
{
    return (ctrl != NULL) ? ctrl->fan_state : FAN_OFF;
}

bool temp_controller_is_safe_state(const temp_controller_t *ctrl)
{
    return (ctrl != NULL) ? ctrl->in_safe_state : true;
}
