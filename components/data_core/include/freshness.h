#pragma once
#include <stdbool.h>
#include <stdint.h>

/* One answer to "is this reading still current?" for every consumer: the
 * REST API's "stale" flag and HA's expire_after (mqtt_json.h). Pure. */
#define READING_STALE_AFTER_S 7200

/* Age in seconds of a reading taken at wall-clock `epoch`. False if unknown
 * because the hub's clock isn't set (now_epoch 0) -- never "0 s old". */
static inline bool reading_age(uint32_t now_epoch, uint32_t epoch, uint32_t *age_s)
{
    if (now_epoch == 0) return false;
    *age_s = now_epoch > epoch ? now_epoch - epoch : 0;
    return true;
}

static inline bool reading_is_stale(bool age_known, uint32_t age_s)
{
    return !age_known || age_s >= READING_STALE_AFTER_S;
}
