/* plant_values_fill(): what GET /api/v1/plants shows for a plant. A value heard
 * since the restart wins; otherwise the plant's last history value; otherwise
 * none. After a reboot the sensor registry starts empty, and one MiFlora
 * advert carries one value, so without the history fallback a plant would
 * show "-" for everything not yet heard again. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "plant_values.h"
#include "storage.h"

static plant_hist_t hist_all(void)
{
    plant_hist_t h = { .found = true, .temp_dc = 57, .moisture_pct = 28, .lux = 372,
                       .conductivity_us = 194, .battery_pct = 90 };
    return h;
}

static void test_no_live_no_history(void)
{
    plant_values_t v;
    plant_hist_t h = { .found = false };
    plant_values_fill(&v, NULL, &h);
    assert(!v.has_temp && !v.has_moisture && !v.has_lux && !v.has_conductivity && !v.has_battery);
}

static void test_history_only(void)          /* not heard since the restart (Plant 2) */
{
    plant_values_t v;
    plant_hist_t h = hist_all();
    plant_values_fill(&v, NULL, &h);
    assert(v.has_temp && v.temp_dc == 57);
    assert(v.has_moisture && v.moisture_pct == 28);
    assert(v.has_lux && v.lux == 372);
    assert(v.has_conductivity && v.conductivity_us == 194);
    assert(v.has_battery && v.battery_pct == 90);
}

static void test_live_partial_fills_from_history(void)   /* heard once: lux only (Plant 1) */
{
    plant_values_t v;
    mibeacon_t live;
    memset(&live, 0, sizeof live);
    live.has_lux = true; live.lux = 410;
    plant_hist_t h = hist_all();
    plant_values_fill(&v, &live, &h);
    assert(v.has_lux && v.lux == 410);                    /* live wins */
    assert(v.has_temp && v.temp_dc == 57);                /* the rest from history */
    assert(v.has_moisture && v.moisture_pct == 28);
    assert(v.has_conductivity && v.conductivity_us == 194);
    assert(v.has_battery && v.battery_pct == 90);
}

static void test_live_complete_ignores_history(void)
{
    plant_values_t v;
    mibeacon_t live;
    memset(&live, 0, sizeof live);
    live.has_temp = true; live.temp_dc = -12;
    live.has_moisture = true; live.moisture_pct = 0;     /* 0 % is a real value */
    live.has_lux = true; live.lux = 0;
    live.has_conductivity = true; live.conductivity_us = 0;
    live.has_battery = true; live.battery_pct = 5;
    plant_hist_t h = hist_all();
    plant_values_fill(&v, &live, &h);
    assert(v.temp_dc == -12 && v.moisture_pct == 0 && v.lux == 0 && v.conductivity_us == 0 && v.battery_pct == 5);
}

static void test_history_gaps_stay_missing(void)          /* NONE markers in the record */
{
    plant_values_t v;
    plant_hist_t h = { .found = true, .temp_dc = STORAGE_TEMP_NONE, .moisture_pct = 40,
                       .lux = STORAGE_LUX_NONE, .conductivity_us = STORAGE_U16_NONE,
                       .battery_pct = STORAGE_U8_NONE };
    plant_values_fill(&v, NULL, &h);
    assert(!v.has_temp && v.has_moisture && v.moisture_pct == 40);
    assert(!v.has_lux && !v.has_conductivity && !v.has_battery);
}

int main(void)
{
    test_no_live_no_history();
    test_history_only();
    test_live_partial_fills_from_history();
    test_live_complete_ignores_history();
    test_history_gaps_stay_missing();
    printf("test_plant_values: OK\n");
    return 0;
}
