#include "fan_sim.h"

static bool s_on = false;

void fan_sim_reset(void)
{
    s_on = false;
}

status_t fan_sim_set(bool on)
{
    s_on = on;
    return STATUS_OK;
}

bool fan_sim_is_on(void)
{
    return s_on;
}
