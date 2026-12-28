#pragma once

#include <stdbool.h>

/**
 * @brief Make a synchronous request to the LG webOS Luna Service API.
 *
 * @param uri Service URI + Method (Example: "luna://com.webos.service.config/getConfigs")
 * @param payload Parameters for the service call in JSON.
 * @param out Result of the service call. (In case of a fatal error, this may not be in JSON format)
 * @return Whether the service call is successful.
 */
bool webos_luna_service_call_sync(const char *uri, const char *payload, char **out);