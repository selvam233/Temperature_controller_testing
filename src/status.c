#include "status.h"

const char *status_to_string(status_t status)
{
    const char *text = "UNKNOWN";

    switch (status) {
    case STATUS_OK:           text = "OK";           break;
    case STATUS_ERR_NULL:     text = "ERR_NULL";     break;
    case STATUS_ERR_PARAM:    text = "ERR_PARAM";    break;
    case STATUS_ERR_SENSOR:   text = "ERR_SENSOR";   break;
    case STATUS_ERR_RANGE:    text = "ERR_RANGE";    break;
    case STATUS_ERR_ACTUATOR: text = "ERR_ACTUATOR"; break;
    default:                  break; /* keep "UNKNOWN" */
    }
    return text;
}
