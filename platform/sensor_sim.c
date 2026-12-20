#include "sensor_sim.h"

typedef struct {
    status_t status;
    int16_t  value_c;
} sample_t;

/* Scenario: ramp up -> fan ON at 30 -> hysteresis band -> fan OFF at 25 ->
 * second heat-up -> sensor failure -> recovery -> invalid readings. */
static const sample_t k_script[] = {
    { STATUS_OK, 22 }, { STATUS_OK, 26 }, { STATUS_OK, 29 }, { STATUS_OK, 30 },
    { STATUS_OK, 33 }, { STATUS_OK, 29 }, { STATUS_OK, 27 }, { STATUS_OK, 25 },
    { STATUS_OK, 24 }, { STATUS_OK, 27 }, { STATUS_OK, 35 },
    { STATUS_ERR_SENSOR, 0 },            /* injected sensor failure        */
    { STATUS_OK, 31 },                   /* recovery                       */
    { STATUS_OK, 200 },                  /* invalid: above max             */
    { STATUS_OK, 28 },
    { STATUS_OK, -60 },                  /* invalid: below min             */
    { STATUS_OK, 20 }
};

#define SCRIPT_LEN (sizeof(k_script) / sizeof(k_script[0]))

static size_t s_index = 0U;

void sensor_sim_reset(void)
{
    s_index = 0U;
}

size_t sensor_sim_count(void)
{
    return SCRIPT_LEN;
}

status_t sensor_sim_read(int16_t *temp_c)
{
    status_t status = STATUS_ERR_NULL;

    if (temp_c != NULL) {
        if (s_index >= SCRIPT_LEN) {
            status = STATUS_ERR_SENSOR;       /* script exhausted */
        } else {
            const sample_t *sample = &k_script[s_index];
            s_index++;
            status = sample->status;
            if (status == STATUS_OK) {
                *temp_c = sample->value_c;
            }
        }
    }
    return status;
}
