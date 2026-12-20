/* Composition root: wires the simulated platform to the application. */
#include <stdint.h>
#include <stdlib.h>
#include "app.h"
#include "fan_sim.h"
#include "sensor_sim.h"

int main(void)
{
    sensor_sim_reset();
    fan_sim_reset();
    return (app_run((uint32_t)sensor_sim_count()) == STATUS_OK)
               ? EXIT_SUCCESS : EXIT_FAILURE;
}
