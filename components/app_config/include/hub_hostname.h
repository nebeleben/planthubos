#pragma once

/* "planthub-" + up to 15 name chars + NUL; lwIP/esp_netif accept up to 32 */
#define HUB_HOSTNAME_MAX 32

/* DHCP hostname for a hub called hub_name: "planthub-<name>", lower case,
 * '_' -> '-', anything outside [a-z0-9-] dropped, no leading/trailing '-'.
 * A leading "planthub-"/"planthub_" (any case) is dropped first, so the
 * default name "PlantHub-B69C" gives "planthub-b69c". Empty -> "planthub". */
void hub_hostname(const char *hub_name, char out[HUB_HOSTNAME_MAX]);
