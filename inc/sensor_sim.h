/**
 * @file sensor_sim.h
 * @brief Software temperature sensor: replays a fixed scripted scenario that
 *        includes a sensor failure and out-of-range readings.
 */
#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include <stddef.h>
#include <stdint.h>
#include "status.h"

/** Rewind the script to the first sample. */
void sensor_sim_reset(void);

/** @return Number of samples in the script. */
size_t sensor_sim_count(void);

/**
 * @brief Return the next scripted sample.
 * @return STATUS_OK with *temp_c set, STATUS_ERR_NULL for NULL, or
 *         STATUS_ERR_SENSOR for an injected failure / exhausted script.
 *         Out-of-range samples are returned as STATUS_OK: judging them is the
 *         controller's job, exactly as with a real ADC.
 */
status_t sensor_sim_read(int16_t *temp_c);

#endif /* SENSOR_SIM_H */
