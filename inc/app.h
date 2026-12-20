/**
 * @file app.h
 * @brief Application layer: runs the control loop and logs each cycle.
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "status.h"

/**
 * @brief Run @p cycles control cycles, printing one table row per cycle.
 * @return STATUS_OK if the loop ran (individual cycle errors are logged, not
 *         fatal: the controller already put the fan in its safe state), or
 *         the init error if the controller could not be initialised.
 */
status_t app_run(uint32_t cycles);

#endif /* APP_H */
