#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Parses a probe address from a request body into mac[6]. Two forms, upper
 * or lower case, and the whole string must be the address:
 *   "80:EA:CA:89:15:AC"  as every GET of this API prints it
 *   "80EACA8915AC"       as it stands in a URL path
 * The first form matters: the web UI sends back the address it was given.
 * Up to 1.2.x only the second was accepted, so assigning a probe from the
 * UI answered "bad mac"; nobody noticed, because the hub created a plant
 * for every probe by itself. No ESP includes: host-tested. */
bool mac_parse_str(const char *s, uint8_t mac[6]);
