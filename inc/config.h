/**
 * @file config.h
 * @brief Compile-time temperature configuration (whole degrees Celsius).
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

#define TEMP_FAN_ON_THRESHOLD_C   ((int16_t)30)   /**< Fan ON  when temp >= this. */
#define TEMP_FAN_OFF_THRESHOLD_C  ((int16_t)25)   /**< Fan OFF when temp <= this. */
#define TEMP_MIN_VALID_C          ((int16_t)-40)  /**< Lowest physically valid.   */
#define TEMP_MAX_VALID_C          ((int16_t)125)  /**< Highest physically valid.  */

#endif /* CONFIG_H */
