#include <string.h>
#include "plant_values.h"
#include "storage.h"

void plant_values_fill(plant_values_t *out, const mibeacon_t *live, const plant_hist_t *hist)
{
    memset(out, 0, sizeof *out);
    const bool h = hist && hist->found;

    if (live && live->has_temp) { out->has_temp = true; out->temp_dc = live->temp_dc; }
    else if (h && hist->temp_dc != STORAGE_TEMP_NONE) { out->has_temp = true; out->temp_dc = hist->temp_dc; }

    if (live && live->has_moisture) { out->has_moisture = true; out->moisture_pct = live->moisture_pct; }
    else if (h && hist->moisture_pct != STORAGE_U8_NONE) { out->has_moisture = true; out->moisture_pct = hist->moisture_pct; }

    if (live && live->has_lux) { out->has_lux = true; out->lux = live->lux; }
    else if (h && hist->lux != STORAGE_LUX_NONE) { out->has_lux = true; out->lux = hist->lux; }

    if (live && live->has_conductivity) { out->has_conductivity = true; out->conductivity_us = live->conductivity_us; }
    else if (h && hist->conductivity_us != STORAGE_U16_NONE) { out->has_conductivity = true; out->conductivity_us = hist->conductivity_us; }

    if (live && live->has_battery) { out->has_battery = true; out->battery_pct = live->battery_pct; }
    else if (h && hist->battery_pct != STORAGE_U8_NONE) { out->has_battery = true; out->battery_pct = hist->battery_pct; }
}
