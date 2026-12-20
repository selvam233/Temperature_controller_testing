/**
 * @file sensor_driver.h
 * @brief Driver-layer interface to the temperature sensor.
 *
 * The controller depends ONLY on this header. In unit tests CMock replaces it;
 * in the simulation it forwards to platform/sensor_sim.
 */
#ifndef SENSOR_DRIVER_H
#define SENSOR_DRIVER_H

#include <stdint.h>
#include "status.h"

/**
 * @brief Read the current temperature.
 * @param[out] temp_c Receives the temperature in whole degrees Celsius.
 * @return STATUS_OK, STATUS_ERR_NULL if @p temp_c is NULL, or a sensor error.
 *         On any error *temp_c is left unchanged.
 */
status_t sensor_driver_read(int16_t *temp_c);

#endif /* SENSOR_DRIVER_H */
