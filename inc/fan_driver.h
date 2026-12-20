/**
 * @file fan_driver.h
 * @brief Driver-layer interface to the cooling fan (actuator).
 */
#ifndef FAN_DRIVER_H
#define FAN_DRIVER_H

#include "status.h"

typedef enum {
    FAN_OFF = 0,
    FAN_ON  = 1
} fan_state_t;

/**
 * @brief Command the fan.
 * @return STATUS_OK, STATUS_ERR_PARAM for an invalid state value, or
 *         STATUS_ERR_ACTUATOR if the hardware could not be commanded.
 */
status_t fan_driver_set(fan_state_t state);

#endif /* FAN_DRIVER_H */
