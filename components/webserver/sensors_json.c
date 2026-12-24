#include "plant_values.h"
#include "sensors_json.h"
#include "freshness.h"
#include "app_config.h"
#include "swarm_store.h"
#include "plants.h"
#include "storage.h"
#include <stdio.h>

/* ---------------- shared field helpers ---------------- */

/* {temp, moisture, lux, conductivity} straight off a mibeacon_t's has_x /
 * x value pairs -- the reading fields every "live registry entry" shape
 * (sensor_json(), plant_json()'s live branch) carries identically. */
static void add_reading_fields(cJSON *o, const mibeacon_t *m)
{
    if (m->has_temp) cJSON_AddNumberToObject(o, "temp", m->temp_dc / 10.0);
    else cJSON_AddNullToObject(o, "temp");
    if (m->has_moisture) cJSON_AddNumberToObject(o, "moisture", m->moisture_pct);
    else cJSON_AddNullToObject(o, "moisture");
    if (m->has_lux) cJSON_AddNumberToObject(o, "lux", m->lux);
    else cJSON_AddNullToObject(o, "lux");
    if (m->has_conductivity) cJSON_AddNumberToObject(o, "conductivity", m->conductivity_us);
    else cJSON_AddNullToObject(o, "conductivity");
}

static void add_mac_str(cJSON *o, const char *key, const uint8_t mac[6])
{
    char buf[18];
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    cJSON_AddStringToObject(o, key, buf);
}

/* {mac, name, rssi} of the node currently attributed as `e`'s source (M5b) --
 * shared by sensor_json()'s "via" and probe_core_json()'s "via" below. Only
 * call when e->via_node_valid. */
static cJSON *via_json(const sensor_entry_t *e)
{
    cJSON *via = cJSON_CreateObject();
    add_mac_str(via, "mac", e->via_node);
    char node_name[SWARM_NODE_NAME_LEN + 1];
    if (swarm_store_node_name(e->via_node, node_name) && node_name[0] != '\0') {
        cJSON_AddStringToObject(via, "name", node_name);
    } else {
        cJSON_AddNullToObject(via, "name");
    }
    cJSON_AddNumberToObject(via, "rssi", e->best_rssi);
    return via;
}

/* {mac, battery, rssi, via} for a currently-live registry entry -- the
 * probe diagnostics bundle shared by probe_json() (which adds
 * last_seen_s/plant_id on top) and plant_json()'s nested "probe" object for
 * an assigned, currently-reporting sensor. */
static cJSON *probe_core_json(const sensor_entry_t *e)
{
    cJSON *o = cJSON_CreateObject();
    add_mac_str(o, "mac", e->mac);
    if (e->latest.has_battery) cJSON_AddNumberToObject(o, "battery", e->latest.battery_pct);
    else cJSON_AddNullToObject(o, "battery");
    cJSON_AddNumberToObject(o, "rssi", e->best_rssi);
    if (e->via_node_valid) cJSON_AddItemToObject(o, "via", via_json(e));
    else cJSON_AddNullToObject(o, "via");
    return o;
}

/* now_uptime_s - last_seen_s, both esp_timer uptime seconds off the same
 * monotonic clock -- floor-at-zero clamp, same defensive spirit as
 * swarm.c's identical age conversion (node_ota.c's next_offset clamp is the
 * same pattern again). */
static uint32_t age_s(uint32_t now_uptime_s, uint32_t last_seen_s)
{
    return (now_uptime_s >= last_seen_s) ? (now_uptime_s - last_seen_s) : 0;
}

/* ---------------- sensor_json() -- SSE's full shape, unchanged ---------------- */

cJSON *sensor_json(const sensor_entry_t *e)
{
    cJSON *o = cJSON_CreateObject();
    add_mac_str(o, "mac", e->mac);
    char name[33];
    if (app_config_get_sensor_name(e->mac, name)) cJSON_AddStringToObject(o, "name", name);
    else cJSON_AddNullToObject(o, "name");
    add_reading_fields(o, &e->latest);
    if (e->latest.has_battery) cJSON_AddNumberToObject(o, "battery", e->latest.battery_pct);
    else cJSON_AddNullToObject(o, "battery");
    cJSON_AddNumberToObject(o, "last_seen_s", e->last_seen_s);
    if (e->via_node_valid) cJSON_AddItemToObject(o, "via", via_json(e));
    else cJSON_AddNullToObject(o, "via");
    return o;
}

/* ---------------- probe_json() -- demoted GET /api/v1/sensors ---------------- */

cJSON *probe_json(const sensor_entry_t *e, uint8_t plant_id, uint32_t now_uptime_s)
{
    cJSON *o = probe_core_json(e);
    char name[33];
    if (app_config_get_sensor_name(e->mac, name)) cJSON_AddStringToObject(o, "name", name);
    else cJSON_AddNullToObject(o, "name");
    cJSON_AddNumberToObject(o, "last_seen_s", age_s(now_uptime_s, e->last_seen_s));
    if (plant_id != 0) cJSON_AddNumberToObject(o, "plant_id", plant_id);
    else cJSON_AddNullToObject(o, "plant_id");
    return o;
}

/* ---------------- plant_json() -- GET /api/v1/plants ---------------- */

static void add_age_fields(cJSON *o, bool known, uint32_t age)
{
    if (known) cJSON_AddNumberToObject(o, "last_seen_s", age);
    else cJSON_AddNullToObject(o, "last_seen_s");
    cJSON_AddBoolToObject(o, "stale", reading_is_stale(known, age));
}

static void add_plant_values(cJSON *o, const plant_values_t *v)
{
    if (v->has_temp) cJSON_AddNumberToObject(o, "temp", v->temp_dc / 10.0);
    else cJSON_AddNullToObject(o, "temp");
    if (v->has_moisture) cJSON_AddNumberToObject(o, "moisture", v->moisture_pct);
    else cJSON_AddNullToObject(o, "moisture");
    if (v->has_lux) cJSON_AddNumberToObject(o, "lux", v->lux);
    else cJSON_AddNullToObject(o, "lux");
    if (v->has_conductivity) cJSON_AddNumberToObject(o, "conductivity", v->conductivity_us);
    else cJSON_AddNullToObject(o, "conductivity");
    if (v->has_battery) cJSON_AddNumberToObject(o, "battery", v->battery_pct);
    else cJSON_AddNullToObject(o, "battery");
}

cJSON *plant_json(const plant_entry_t *p, const registry_t *snap,
                   uint32_t now_uptime_s, uint32_t now_epoch)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "id", p->id);
    cJSON_AddStringToObject(o, "name", p->name);   /* "" = unnamed; UI renders "Plant <id>" */

    /* Live: the assigned mac is in the registry, i.e. heard at least once
     * since the restart. The registry lives in RAM only, so after a reboot
     * it starts empty, and one MiFlora advert carries one value: a value not
     * heard again yet comes from the plant's last history record instead
     * (spec section 2: "keeps showing last known values, nothing is
     * blanked"). plant_values_fill() decides per value: live, else history,
     * else none. */
    int idx = p->mac_valid ? registry_find(snap, p->mac) : -1;
    const sensor_entry_t *e = idx >= 0 ? &snap->sensors[idx] : NULL;
    const mibeacon_t *live = e ? &e->latest : NULL;

    plant_hist_t hist = { .found = false };
    uint32_t hist_epoch = 0;
    bool complete = live && live->has_temp && live->has_moisture && live->has_lux &&
                    live->has_conductivity && live->has_battery;
    if (!complete)
        hist.found = plants_last_values(p->id, &hist.temp_dc, &hist.moisture_pct, &hist.lux,
                                        &hist.conductivity_us, &hist.battery_pct, &hist_epoch);

    plant_values_t v;
    plant_values_fill(&v, live, &hist);
    add_plant_values(o, &v);

    if (e) {
        add_age_fields(o, true, age_s(now_uptime_s, e->last_seen_s));
        cJSON_AddItemToObject(o, "probe", probe_core_json(e));
        return o;
    }

    /* Not heard since the restart: probe-less, a probe not heard again yet,
     * or a pre-assigned replacement probe never heard at all (api_v1.c's
     * plants_probe_post comment). The history doesn't record which probe a
     * value came from, so these can't be told apart here; the age is that of
     * the last history record. */
    if (hist.found) {
        uint32_t age = 0;
        bool known = reading_age(now_epoch, hist_epoch, &age);
        add_age_fields(o, known, age);
    } else {
        add_age_fields(o, false, 0);
    }

    if (p->mac_valid) {
        /* assigned but not heard since the restart: the target mac with
         * nulled-out live diagnostics */
        cJSON *probe = cJSON_CreateObject();
        add_mac_str(probe, "mac", p->mac);
        cJSON_AddNullToObject(probe, "battery");
        cJSON_AddNullToObject(probe, "rssi");
        cJSON_AddNullToObject(probe, "via");
        cJSON_AddItemToObject(o, "probe", probe);
    } else {
        cJSON_AddNullToObject(o, "probe");
    }
    return o;
}
