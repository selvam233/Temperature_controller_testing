#include "app.h"
#include <stdio.h>
#include "temp_controller.h"

static const char *fan_text(fan_state_t state)
{
    return (state == FAN_ON) ? "ON " : "OFF";
}

status_t app_run(uint32_t cycles)
{
    temp_controller_t ctrl;
    uint32_t errors = 0U;
    uint32_t cycle;
    status_t status = temp_controller_init(&ctrl);

    if (status != STATUS_OK) {
        (void)printf("init failed: %s\n", status_to_string(status));
        return status;
    }

    (void)printf("cycle  temp  fan  safe  status\n");
    (void)printf("-----  ----  ---  ----  ------------\n");

    for (cycle = 0U; cycle < cycles; cycle++) {
        status = temp_controller_update(&ctrl);
        if (status != STATUS_OK) {
            errors++;
        }

        (void)printf("%5lu  ", (unsigned long)(cycle + 1U));
        if (ctrl.has_reading) {
            (void)printf("%4d  ", (int)ctrl.last_temp_c);
        } else {
            (void)printf(" ---  ");
        }
        (void)printf("%s  %-4s  %s\n", fan_text(ctrl.fan_state),
                     temp_controller_is_safe_state(&ctrl) ? "YES" : "no",
                     status_to_string(status));
    }

    (void)printf("done: %lu cycles, %lu with errors\n",
                 (unsigned long)cycles, (unsigned long)errors);
    return STATUS_OK;
}
