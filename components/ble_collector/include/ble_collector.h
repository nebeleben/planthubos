#pragma once
#include "esp_err.h"

esp_err_t ble_collector_start(void);

/* Forgets a probe the user deleted: takes it out of the daily battery-poll
 * schedule. Safe to call when the collector never started (nothing to do).
 * A poll of that probe already under way still finishes; its result puts
 * the probe back, which a probe in range would do by itself seconds later
 * with its next advertisement. */
void ble_collector_forget(const uint8_t mac[6]);
