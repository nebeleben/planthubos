#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "mqtt_json.h"

#define HAS(s) assert(strstr(j, s) != NULL)
#define HASNT(s) assert(strstr(j, s) == NULL)

int main(void)
{
    char t[128], j[640];
    const char *H = "PlantHub-B69C";
    const char *ID = "7c4fadd1b69c";

    /* hub id: the WiFi MAC, lower-case hex -- survives a hub rename */
    char hid[MQTT_HUB_ID_LEN + 1];
    const uint8_t mac[6] = { 0x7c, 0x4f, 0xad, 0xd1, 0xb6, 0x9c };
    mqtt_hub_id(mac, hid);
    assert(strcmp(hid, ID) == 0);

    /* state/status topics stay on the hub name (unchanged) */
    assert(mqtt_topic_state(t, sizeof t, H, 7));
    assert(strcmp(t, "planthub/PlantHub-B69C/plant/7/state") == 0);
    assert(mqtt_topic_avail(t, sizeof t, H));
    assert(strcmp(t, "planthub/PlantHub-B69C/status") == 0);
    assert(mqtt_topic_last_seen(t, sizeof t, H, 7));
    assert(strcmp(t, "planthub/PlantHub-B69C/plant/7/last_seen") == 0);
    char small[8];
    assert(!mqtt_topic_state(small, sizeof small, H, 7));

    /* discovery topics carry the hub id as HA's node_id: two hubs never collide */
    assert(mqtt_topic_discovery(t, sizeof t, ID, 7, "temp"));
    assert(strcmp(t, "homeassistant/sensor/planthub_7c4fadd1b69c/plant_7_temp/config") == 0);
    assert(mqtt_topic_discovery(t, sizeof t, "000000000001", 7, "temp"));
    assert(strcmp(t, "homeassistant/sensor/planthub_000000000001/plant_7_temp/config") == 0);
    assert(mqtt_topic_hub_discovery(t, sizeof t, ID));
    assert(strcmp(t, "homeassistant/binary_sensor/planthub_7c4fadd1b69c/status/config") == 0);
    /* the pre-fix topic, only to find and remove a hub's own old configs */
    assert(mqtt_topic_discovery_v1(t, sizeof t, 7, "temp"));
    assert(strcmp(t, "homeassistant/sensor/planthub_plant_7_temp/config") == 0);

    /* every metric has a discovery config; rssi and last_seen are new */
    assert(MQTT_METRIC_COUNT == 7);
    for (size_t i = 0; i < MQTT_METRIC_COUNT; i++) {
        assert(mqtt_json_discovery(j, sizeof j, ID, H, 255, "", MQTT_METRICS[i]));
        /* worst case fits: 32-char name of characters that all need escaping */
        assert(mqtt_json_discovery(j, sizeof j, ID, H, 255,
               "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"", MQTT_METRICS[i]));
    }
    assert(MQTT_METRIC_COUNT_V1 == 5);

    mqtt_state_t st = { .has_temp = 1, .temp_c = 27.3f, .has_moisture = 1,
                        .moisture_pct = 18, .rssi = -88 };
    assert(mqtt_json_state(j, sizeof j, &st));
    assert(strcmp(j, "{\"temp\":27.3,\"moisture\":18,\"rssi\":-88}") == 0);
    mqtt_state_t none = { .rssi = -70 };
    assert(mqtt_json_state(j, sizeof j, &none));
    assert(strcmp(j, "{\"rssi\":-70}") == 0);

    /* last seen: the reading's time as ISO 8601 UTC, on its own topic */
    assert(mqtt_format_time(t, sizeof t, 1797867803));
    assert(strcmp(t, "2026-12-21T15:43:23Z") == 0);
    assert(!mqtt_format_time(small, sizeof small, 1797867803));

    /* plant metric config */
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "Palme", "temp"));
    HAS("\"name\":\"Temperature\"");                 /* HA prefixes the device name itself */
    HAS("\"uniq_id\":\"planthub_7c4fadd1b69c_plant_7_temp\"");
    HAS("\"stat_t\":\"planthub/PlantHub-B69C/plant/7/state\"");
    HAS("\"avty_t\":\"planthub/PlantHub-B69C/status\"");
    HAS("\"val_tpl\":\"{{ value_json.temp | default('') }}\"");   /* absent field: HA ignores '' and keeps the last value */
    HAS("\"dev_cla\":\"temperature\"");
    HAS("\"unit_of_meas\":\"\\u00b0C\"");
    HAS("\"stat_cla\":\"measurement\"");
    HAS("\"exp_aft\":7200");                         /* 2 h without news -> unavailable */
    HASNT("ent_cat");
    HAS("\"dev\":{\"ids\":[\"planthub_7c4fadd1b69c_plant_7\"],\"name\":\"Palme\",\"mf\":\"PlantHub\",\"mdl\":\"Plant\",\"via_device\":\"planthub_7c4fadd1b69c\"}");
    assert(j[strlen(j) - 1] == '}');

    /* unnamed plant: device "Plant <id>"; conductivity has no device class */
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "", "conductivity"));
    HAS("\"name\":\"Conductivity\"");
    HAS("\"name\":\"Plant 7\"");
    HASNT("dev_cla");
    HAS("\"unit_of_meas\":\"\\u00b5S/cm\"");

    /* battery and signal strength are diagnostics */
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "", "battery"));
    HAS("\"ent_cat\":\"diagnostic\"");
    HAS("\"dev_cla\":\"battery\"");
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "", "rssi"));
    HAS("\"name\":\"Signal strength\"");
    HAS("\"dev_cla\":\"signal_strength\"");
    HAS("\"unit_of_meas\":\"dBm\"");
    HAS("\"val_tpl\":\"{{ value_json.rssi | default('') }}\"");
    HAS("\"ent_cat\":\"diagnostic\"");

    /* last seen: a timestamp that does NOT expire (it says how old the rest is) */
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "", "last_seen"));
    HAS("\"name\":\"Last seen\"");
    HAS("\"dev_cla\":\"timestamp\"");
    HAS("\"stat_t\":\"planthub/PlantHub-B69C/plant/7/last_seen\"");
    HASNT("val_tpl");
    HAS("\"ent_cat\":\"diagnostic\"");
    HASNT("exp_aft");
    HASNT("unit_of_meas");
    HASNT("stat_cla");

    assert(!mqtt_json_discovery(j, sizeof j, ID, H, 1, "", "bogus"));

    /* names are escaped */
    assert(mqtt_json_discovery(j, sizeof j, ID, H, 7, "a\"b\\c\td", "temp"));
    HAS("\"name\":\"a\\\"b\\\\c\\u0009d\"");

    /* hub device: a connectivity sensor on the status topic declares it */
    assert(mqtt_json_hub_discovery(j, sizeof j, ID, H, "1.0.0", "192.168.178.226"));
    HAS("\"name\":\"Status\"");
    HAS("\"uniq_id\":\"planthub_7c4fadd1b69c_status\"");
    HAS("\"stat_t\":\"planthub/PlantHub-B69C/status\"");
    HAS("\"pl_on\":\"online\"");
    HAS("\"pl_off\":\"offline\"");
    HAS("\"dev_cla\":\"connectivity\"");
    HAS("\"ent_cat\":\"diagnostic\"");
    HASNT("avty_t");                                 /* offline must show as "disconnected", not unavailable */
    HAS("\"dev\":{\"ids\":[\"planthub_7c4fadd1b69c\"],\"name\":\"PlantHub-B69C\",\"mf\":\"PlantHub\",\"mdl\":\"PlantHub hub\",\"sw\":\"1.0.0\",\"cu\":\"http://192.168.178.226/\"}");
    assert(mqtt_json_hub_discovery(j, sizeof j, ID, H, "1.0.0", ""));
    HASNT("\"cu\"");                                 /* no IP yet: no link */

    /* clean break: recognise this hub's own pre-fix configs, never another hub's */
    const char *mine = "{\"name\":\"Plant 3 temp\",\"uniq_id\":\"planthub_plant_3_temp\",\"stat_t\":\"planthub/PlantHub-B69C/plant/3/state\",\"avty_t\":\"planthub/PlantHub-B69C/status\"}";
    const char *other = "{\"name\":\"Monstera temp\",\"uniq_id\":\"planthub_plant_3_temp\",\"stat_t\":\"planthub/PlantHub-7814/plant/3/state\"}";
    const char *prefix_hub = "{\"stat_t\":\"planthub/PlantHub-B69C2/plant/3/state\"}";
    assert(mqtt_v1_discovery_is_ours(mine, strlen(mine), H, 3));
    assert(!mqtt_v1_discovery_is_ours(mine, strlen(mine), H, 30));
    assert(!mqtt_v1_discovery_is_ours(other, strlen(other), H, 3));
    assert(!mqtt_v1_discovery_is_ours(prefix_hub, strlen(prefix_hub), H, 3));
    assert(!mqtt_v1_discovery_is_ours("", 0, H, 3));    /* the empty retained message our own delete echoes */
    assert(!mqtt_v1_discovery_is_ours(mine, 40, H, 3)); /* not NUL-terminated: only len bytes count */

    uint8_t pid = 0;
    const char *tp = "homeassistant/sensor/planthub_plant_12_temp/config";
    assert(mqtt_parse_v1_discovery_topic(tp, strlen(tp), &pid) && pid == 12);
    const char *tq = "homeassistant/sensor/planthub_plant_12_lux/config";
    assert(!mqtt_parse_v1_discovery_topic(tq, strlen(tq), &pid));
    const char *tr = "homeassistant/sensor/planthub_plant_0_temp/config";
    assert(!mqtt_parse_v1_discovery_topic(tr, strlen(tr), &pid));
    const char *ts = "homeassistant/sensor/planthub_plant_256_temp/config";
    assert(!mqtt_parse_v1_discovery_topic(ts, strlen(ts), &pid));
    assert(!mqtt_parse_v1_discovery_topic(tp, 30, &pid));

    printf("test_mqtt_json: OK\n");
    return 0;
}
