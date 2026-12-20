/**
 * @file temp_controller.h
 * @brief Hysteresis temperature controller (pure logic, no hardware access).
 *
 * Rules (see config.h for the numbers):
 *   temp >= ON threshold      -> fan ON
 *   temp <= OFF threshold     -> fan OFF
 *   between the thresholds    -> keep previous fan state
 *   sensor failure / reading outside [MIN, MAX] / actuator failure
 *                             -> SAFE STATE: fan OFF + error returned
 *
 * The safe state is not latched: the next valid reading clears it.
 */
#ifndef TEMP_CONTROLLER_H
#define TEMP_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>
#include "fan_driver.h"
#include "status.h"

typedef struct {
    fan_state_t fan_state;      /**< Last state COMMANDED to the fan.        */
    bool        in_safe_state;  /**< true after an error, until a good read. */
    bool        has_reading;    /**< true if the last sensor read succeeded. */
    int16_t     last_temp_c;    /**< Valid only if has_reading is true.      */
} temp_controller_t;

/** Initialise the controller and command the fan OFF. */
status_t temp_controller_init(temp_controller_t *ctrl);

/** Run one control cycle: read sensor, decide, command fan. */
status_t temp_controller_update(temp_controller_t *ctrl);

/** @return Commanded fan state; FAN_OFF if @p ctrl is NULL. */
fan_state_t temp_controller_get_fan_state(const temp_controller_t *ctrl);

/** @return true if in safe state; true (fail-safe) if @p ctrl is NULL. */
bool temp_controller_is_safe_state(const temp_controller_t *ctrl);

#endif /* TEMP_CONTROLLER_H */
