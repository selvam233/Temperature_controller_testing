#include <stddef.h>
#include "sensor_driver.h"
#include "sensor_sim.h"

/* On real hardware this file would talk to an ADC / I2C device.
 * Here it forwards to the software simulator in platform/. */
status_t sensor_driver_read(int16_t *temp_c)
{
    status_t status = STATUS_ERR_NULL;

    if (temp_c != NULL) {
        status = sensor_sim_read(temp_c);
    }
    return status;
}
