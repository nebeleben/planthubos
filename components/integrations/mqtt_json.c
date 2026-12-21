#include "mqtt_json.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

const char *const MQTT_METRICS[MQTT_METRIC_COUNT] =
    { "temp", "moisture", "lux", "conductivity", "battery", "rssi", "last_seen" };
const char *const MQTT_METRICS_V1[MQTT_METRIC_COUNT_V1] =
    { "temp", "moisture", "lux", "conductivity", "battery" };

/* Bounded appender: every builder below writes through this, so "does it
 * fit" is one flag checked once at the end. */
typedef struct { char *out; size_t cap, pos; bool ok; } buf_t;

static void ap(buf_t *b, const char *fmt, ...)
{
    if (!b->ok) return;
    va_list ap_;
    va_start(ap_, fmt);
    int n = vsnprintf(b->out + b->pos, b->cap - b->pos, fmt, ap_);
    va_end(ap_);
    if (n < 0 || (size_t)n >= b->cap - b->pos) { b->ok = false; return; }
    b->pos += (size_t)n;
}

static bool fmt_ok(int n, size_t cap) { return n >= 0 && (size_t)n < cap; }

void mqtt_hub_id(const uint8_t mac[6], char out[MQTT_HUB_ID_LEN + 1])
{
    snprintf(out, MQTT_HUB_ID_LEN + 1, "%02x%02x%02x%02x%02x%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

bool mqtt_topic_state(char *out, size_t cap, const char *hub, uint8_t plant_id)
{
    return fmt_ok(snprintf(out, cap, "planthub/%s/plant/%u/state", hub, (unsigned)plant_id), cap);
}

bool mqtt_topic_last_seen(char *out, size_t cap, const char *hub, uint8_t plant_id)
{
    return fmt_ok(snprintf(out, cap, "planthub/%s/plant/%u/last_seen", hub, (unsigned)plant_id), cap);
}

bool mqtt_topic_avail(char *out, size_t cap, const char *hub)
{
    return fmt_ok(snprintf(out, cap, "planthub/%s/status", hub), cap);
}

bool mqtt_topic_discovery(char *out, size_t cap, const char *hub_id, uint8_t plant_id, const char *metric)
{
    return fmt_ok(snprintf(out, cap, "homeassistant/sensor/planthub_%s/plant_%u_%s/config",
                           hub_id, (unsigned)plant_id, metric), cap);
}

bool mqtt_topic_hub_discovery(char *out, size_t cap, const char *hub_id)
{
    return fmt_ok(snprintf(out, cap, "homeassistant/binary_sensor/planthub_%s/status/config", hub_id), cap);
}

bool mqtt_topic_discovery_v1(char *out, size_t cap, uint8_t plant_id, const char *metric)
{
    return fmt_ok(snprintf(out, cap, "homeassistant/sensor/planthub_plant_%u_%s/config",
                           (unsigned)plant_id, metric), cap);
}

bool mqtt_json_state(char *out, size_t cap, const mqtt_state_t *st)
{
    buf_t b = { out, cap, 0, cap > 0 };
    ap(&b, "{");
    if (st->has_temp)         ap(&b, "\"temp\":%.1f,", st->temp_c);
    if (st->has_moisture)     ap(&b, "\"moisture\":%u,", st->moisture_pct);
    if (st->has_lux)          ap(&b, "\"lux\":%lu,", (unsigned long)st->lux);
    if (st->has_conductivity) ap(&b, "\"conductivity\":%u,", st->conductivity);
    if (st->has_battery)      ap(&b, "\"battery\":%u,", st->battery_pct);
    ap(&b, "\"rssi\":%d", st->rssi);
    ap(&b, "}");
    return b.ok;
}

bool mqtt_format_time(char *out, size_t cap, uint32_t epoch)
{
    time_t t = (time_t)epoch;
    struct tm tm;
    gmtime_r(&t, &tm);
    return strftime(out, cap, "%Y-%m-%dT%H:%M:%SZ", &tm) > 0;
}

typedef struct {
    const char *metric;
    const char *name;           /* entity name; HA shows it after the device (plant) name */
    const char *field;          /* key in the state payload; NULL: own topic, plain payload (last_seen) */
    const char *dev_cla;        /* NULL: none (conductivity) */
    const char *unit;           /* JSON-ready (non-ASCII as \u escapes); NULL: none */
    bool measurement;           /* stat_cla measurement */
    bool expires;               /* exp_aft MQTT_EXPIRE_AFTER_S */
    bool diagnostic;            /* ent_cat diagnostic */
} metric_info_t;

static const metric_info_t METRIC_INFO[MQTT_METRIC_COUNT] = {
    { "temp",         "Temperature",     "temp",         "temperature",     "\\u00b0C",    true,  true,  false },
    { "moisture",     "Moisture",        "moisture",     "moisture",        "%",           true,  true,  false },
    { "lux",          "Illuminance",     "lux",          "illuminance",     "lx",          true,  true,  false },
    { "conductivity", "Conductivity",    "conductivity", NULL,              "\\u00b5S/cm", true,  true,  false },
    { "battery",      "Battery",         "battery",      "battery",         "%",           true,  true,  true  },
    { "rssi",         "Signal strength", "rssi",         "signal_strength", "dBm",         true,  true,  true  },
    { "last_seen",    "Last seen",       NULL,           "timestamp",       NULL,          false, false, true  },
};

static const metric_info_t *find_metric(const char *metric)
{
    for (size_t i = 0; i < MQTT_METRIC_COUNT; i++)
        if (strcmp(METRIC_INFO[i].metric, metric) == 0) return &METRIC_INFO[i];
    return NULL;
}

/* JSON string escaping for user-supplied names: '"' and '\\' get a
 * backslash, control characters become \u00XX; everything else (incl.
 * UTF-8 bytes) passes through. Truncates rather than overflowing dst. */
static void json_escape(const char *src, char *dst, size_t dst_cap)
{
    if (dst_cap == 0) return;
    size_t pos = 0;
    for (const unsigned char *p = (const unsigned char *)src; *p; p++) {
        char unit[8];
        size_t ulen;
        if (*p == '"' || *p == '\\') { unit[0] = '\\'; unit[1] = (char)*p; ulen = 2; }
        else if (*p < 0x20)          { snprintf(unit, sizeof unit, "\\u%04x", (unsigned)*p); ulen = 6; }
        else                         { unit[0] = (char)*p; ulen = 1; }
        if (pos + ulen >= dst_cap) break;
        memcpy(dst + pos, unit, ulen);
        pos += ulen;
    }
    dst[pos] = '\0';
}

bool mqtt_json_discovery(char *out, size_t cap, const char *hub_id, const char *hub,
                         uint8_t plant_id, const char *plant_name, const char *metric)
{
    const metric_info_t *m = find_metric(metric);
    if (!m) return false;

    char fallback[16];
    snprintf(fallback, sizeof fallback, "Plant %u", (unsigned)plant_id);
    char name[6 * 32 + 1];   /* worst case: every byte of a 32-char name escaped to \u00XX */
    json_escape((plant_name && *plant_name) ? plant_name : fallback, name, sizeof name);

    buf_t b = { out, cap, 0, cap > 0 };
    ap(&b, "{\"name\":\"%s\",", m->name);
    ap(&b, "\"uniq_id\":\"planthub_%s_plant_%u_%s\",", hub_id, (unsigned)plant_id, m->metric);
    ap(&b, "\"stat_t\":\"planthub/%s/plant/%u/%s\",", hub, (unsigned)plant_id, m->field ? "state" : "last_seen");
    ap(&b, "\"avty_t\":\"planthub/%s/status\",", hub);
    if (m->field)       ap(&b, "\"val_tpl\":\"{{ value_json.%s | default('') }}\",", m->field);
    if (m->dev_cla)     ap(&b, "\"dev_cla\":\"%s\",", m->dev_cla);
    if (m->unit)        ap(&b, "\"unit_of_meas\":\"%s\",", m->unit);
    if (m->measurement) ap(&b, "\"stat_cla\":\"measurement\",");
    if (m->expires)     ap(&b, "\"exp_aft\":%d,", MQTT_EXPIRE_AFTER_S);
    if (m->diagnostic)  ap(&b, "\"ent_cat\":\"diagnostic\",");
    ap(&b, "\"dev\":{\"ids\":[\"planthub_%s_plant_%u\"],\"name\":\"%s\",\"mf\":\"PlantHub\","
           "\"mdl\":\"Plant\",\"via_device\":\"planthub_%s\"}}",
       hub_id, (unsigned)plant_id, name, hub_id);
    return b.ok;
}

bool mqtt_json_hub_discovery(char *out, size_t cap, const char *hub_id, const char *hub,
                             const char *sw_version, const char *ip)
{
    char sw[64];
    json_escape(sw_version ? sw_version : "", sw, sizeof sw);

    buf_t b = { out, cap, 0, cap > 0 };
    ap(&b, "{\"name\":\"Status\",\"uniq_id\":\"planthub_%s_status\",", hub_id);
    ap(&b, "\"stat_t\":\"planthub/%s/status\",\"pl_on\":\"online\",\"pl_off\":\"offline\",", hub);
    ap(&b, "\"dev_cla\":\"connectivity\",\"ent_cat\":\"diagnostic\",");
    ap(&b, "\"dev\":{\"ids\":[\"planthub_%s\"],\"name\":\"%s\",\"mf\":\"PlantHub\",\"mdl\":\"PlantHub hub\",\"sw\":\"%s\"",
       hub_id, hub, sw);
    if (ip && *ip) ap(&b, ",\"cu\":\"http://%s/\"", ip);
    ap(&b, "}}");
    return b.ok;
}

bool mqtt_v1_discovery_is_ours(const char *payload, size_t len, const char *hub, uint8_t plant_id)
{
    char needle[96];
    int n = snprintf(needle, sizeof needle, "\"stat_t\":\"planthub/%s/plant/%u/state\"", hub, (unsigned)plant_id);
    if (!fmt_ok(n, sizeof needle) || len < (size_t)n) return false;
    for (size_t i = 0; i + (size_t)n <= len; i++)
        if (memcmp(payload + i, needle, (size_t)n) == 0) return true;
    return false;
}

bool mqtt_parse_v1_discovery_topic(const char *topic, size_t len, uint8_t *plant_id)
{
    static const char pre[] = "homeassistant/sensor/planthub_plant_";
    static const char suf[] = "_temp/config";
    size_t pl = sizeof pre - 1, sl = sizeof suf - 1;
    if (len <= pl + sl || memcmp(topic, pre, pl) != 0 || memcmp(topic + len - sl, suf, sl) != 0) return false;
    unsigned v = 0;
    for (size_t i = pl; i < len - sl; i++) {
        if (topic[i] < '0' || topic[i] > '9' || i - pl >= 3) return false;
        v = v * 10 + (unsigned)(topic[i] - '0');
    }
    if (v < 1 || v > 255) return false;
    *plant_id = (uint8_t)v;
    return true;
}
