#include "fan_driver.h"
#include "fan_sim.h"

/* On real hardware this file would write a GPIO/PWM register. */
status_t fan_driver_set(fan_state_t state)
{
    status_t status = STATUS_ERR_PARAM;

    if (state == FAN_ON) {
        status = fan_sim_set(true);
    } else if (state == FAN_OFF) {
        status = fan_sim_set(false);
    } else {
        /* invalid enum value: reject, do not touch the actuator */
    }
    return status;
}
