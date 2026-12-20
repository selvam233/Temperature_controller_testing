/**
 * @file fan_sim.h
 * @brief Software cooling fan: remembers the commanded state.
 */
#ifndef FAN_SIM_H
#define FAN_SIM_H

#include <stdbool.h>
#include "status.h"

void     fan_sim_reset(void);          /**< Fan OFF.                         */
status_t fan_sim_set(bool on);         /**< Command the simulated fan.       */
bool     fan_sim_is_on(void);          /**< Last commanded state.            */

#endif /* FAN_SIM_H */
