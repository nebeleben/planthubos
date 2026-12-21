#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* MQTT topics and payloads, incl. Home Assistant discovery. Pure string
 * building, no ESP-IDF, so it runs in host tests (tests/host/test_mqtt_json.c).
 *
 * Identity: hub is the hub NAME ("PlantHub-B69C"; renameable), hub_id the
 * hub's WiFi MAC as 12 lower-case hex chars (never changes). State/status
 * topics use the name -- readable, and HA follows a rename because every
 * config is republished with the new topics under the same unique ids.
 * Everything HA keys on (unique ids, device ids, discovery topics) uses
 * hub_id, so two hubs on one broker never collide. plant_id is 1-255.
 *
 * All builders return false if the result would not fit in cap. */

#define MQTT_HUB_ID_LEN      12
#define MQTT_EXPIRE_AFTER_S  7200   /* a reading older than 2 h shows as unavailable in HA */

void mqtt_hub_id(const uint8_t mac[6], char out[MQTT_HUB_ID_LEN + 1]);

bool mqtt_topic_state(char *out, size_t cap, const char *hub, uint8_t plant_id);
/*   -> "planthub/<hub>/plant/<id>/state"      (NOT retained)               */
bool mqtt_topic_last_seen(char *out, size_t cap, const char *hub, uint8_t plant_id);
/*   -> "planthub/<hub>/plant/<id>/last_seen"  (retained)
 * State isn't retained because HA would take the replay after its own
 * restart for a fresh reading and restart the expiry; HA restores expiring
 * sensors itself. A timestamp can't go stale, so last_seen is retained.   */
bool mqtt_topic_avail(char *out, size_t cap, const char *hub);
/*   -> "planthub/<hub>/status"   ("online"/"offline", retained, LWT)      */
bool mqtt_topic_discovery(char *out, size_t cap, const char *hub_id, uint8_t plant_id, const char *metric);
/*   -> "homeassistant/sensor/planthub_<hub_id>/plant_<id>_<metric>/config" */
bool mqtt_topic_hub_discovery(char *out, size_t cap, const char *hub_id);
/*   -> "homeassistant/binary_sensor/planthub_<hub_id>/status/config"       */
bool mqtt_topic_discovery_v1(char *out, size_t cap, uint8_t plant_id, const char *metric);
/*   -> "homeassistant/sensor/planthub_plant_<id>_<metric>/config": the
 *      pre-fix (v1.0.x) format, used only to find and remove a hub's own
 *      old configs (clean break, see mqtt_pub.c).                          */

/* Per-plant HA entities, in discovery order. */
#define MQTT_METRIC_COUNT 7
extern const char *const MQTT_METRICS[MQTT_METRIC_COUNT];
/* { "temp","moisture","lux","conductivity","battery","rssi","last_seen" } */
#define MQTT_METRIC_COUNT_V1 5
extern const char *const MQTT_METRICS_V1[MQTT_METRIC_COUNT_V1];
/* the five the pre-fix firmware published */

/* State payload. Only fields whose has_* flag is set are emitted, rssi always:
 * {"temp":27.3,"moisture":18,"lux":585,"conductivity":118,"battery":64,"rssi":-88} */
typedef struct {
    bool  has_temp, has_moisture, has_lux, has_conductivity, has_battery;
    float temp_c;
    uint8_t moisture_pct; uint32_t lux; uint16_t conductivity; uint8_t battery_pct;
    int8_t rssi;
} mqtt_state_t;
bool mqtt_json_state(char *out, size_t cap, const mqtt_state_t *st);

/* last_seen payload: ISO 8601 UTC, "2026-12-21T15:43:23Z". */
bool mqtt_format_time(char *out, size_t cap, uint32_t epoch);

/* One plant entity's discovery config (single line). metric is one of
 * MQTT_METRICS. plant_name "" falls back to "Plant <id>". Entity names are
 * the metric alone ("Temperature"); HA shows them under the device (the
 * plant), e.g. "Palme Temperature". Example, temp of plant 7 "Palme":
 * {"name":"Temperature","uniq_id":"planthub_7c4fadd1b69c_plant_7_temp",
 *  "stat_t":"planthub/PlantHub-B69C/plant/7/state",
 *  "avty_t":"planthub/PlantHub-B69C/status",
 *  "val_tpl":"{{ value_json.temp | default('') }}","dev_cla":"temperature",
 *  "unit_of_meas":"\u00b0C","stat_cla":"measurement","exp_aft":7200,
 *  "dev":{"ids":["planthub_7c4fadd1b69c_plant_7"],"name":"Palme","mf":"PlantHub",
 *         "mdl":"Plant","via_device":"planthub_7c4fadd1b69c"}}
 * default(''): a field missing from a state message is ignored by HA (the
 * last value stays) instead of raising a template error. last_seen never
 * expires (it is what tells you how old everything else is); battery, rssi
 * and last_seen are diagnostics. Returns false on an unknown metric. */
bool mqtt_json_discovery(char *out, size_t cap, const char *hub_id, const char *hub,
                         uint8_t plant_id, const char *plant_name, const char *metric);

/* The hub device, declared by a connectivity sensor on the status topic
 * (no availability topic of its own: offline shows as "disconnected").
 * ip "" = no configuration link. */
bool mqtt_json_hub_discovery(char *out, size_t cap, const char *hub_id, const char *hub,
                             const char *sw_version, const char *ip);

/* Clean break from the pre-fix format: is this retained pre-fix config (len
 * bytes, not NUL-terminated) one THIS hub published for plant_id, i.e. its
 * stat_t is exactly "planthub/<hub>/plant/<id>/state"? Another hub's config
 * on the same topic is never ours. */
bool mqtt_v1_discovery_is_ours(const char *payload, size_t len, const char *hub, uint8_t plant_id);
/* Parses "homeassistant/sensor/planthub_plant_<id>_temp/config" (len bytes)
 * into *plant_id (1-255); false for anything else. */
bool mqtt_parse_v1_discovery_topic(const char *topic, size_t len, uint8_t *plant_id);
