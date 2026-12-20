/**
 * @file status.h
 * @brief Common status/error codes shared by every layer.
 */
#ifndef STATUS_H
#define STATUS_H

typedef enum {
    STATUS_OK = 0,        /**< Operation succeeded.                         */
    STATUS_ERR_NULL,      /**< A required pointer argument was NULL.        */
    STATUS_ERR_PARAM,     /**< An argument had an invalid value.            */
    STATUS_ERR_SENSOR,    /**< The sensor failed to deliver a reading.      */
    STATUS_ERR_RANGE,     /**< Reading is outside the physical valid range. */
    STATUS_ERR_ACTUATOR   /**< The fan/actuator could not be commanded.     */
} status_t;

/** @return A constant, never-NULL, human readable name for @p status. */
const char *status_to_string(status_t status);

#endif /* STATUS_H */
