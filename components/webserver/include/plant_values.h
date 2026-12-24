#pragma once
/* The values GET /api/v1/plants shows for one plant: a value heard since the
 * restart wins, otherwise the plant's last history value, otherwise none.
 * Pure (no ESP-IDF), host-tested in tests/host/test_plant_values.c. */
#include <stdbool.h>
#include <stdint.h>
#include "mibeacon.h"

/* The plant's last history record (plants_last_values()); fields hold the
 * STORAGE_*_NONE markers when that value wasn't recorded. */
typedef struct {
    bool     found;
    int16_t  temp_dc;
    uint8_t  moisture_pct;
    uint32_t lux;
    uint16_t conductivity_us;
    uint8_t  battery_pct;
} plant_hist_t;

typedef struct {
    bool     has_temp, has_moisture, has_lux, has_conductivity, has_battery;
    int16_t  temp_dc;
    uint8_t  moisture_pct;
    uint32_t lux;
    uint16_t conductivity_us;
    uint8_t  battery_pct;
} plant_values_t;

/* live: the probe's values heard since the restart, or NULL if not heard. */
void plant_values_fill(plant_values_t *out, const mibeacon_t *live, const plant_hist_t *hist);
