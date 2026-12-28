#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "plants_table.h"
#include "registry.h"

/* LittleFS-backed plant registry: a single blob at <storage_base>/plants.bin
 * (M8 hardware bring-up fix -- this used to be an NVS blob keyed "plants" in
 * namespace "planthub", the same namespace claim/wifi/swarm state lives in;
 * every mutation rewrote the whole blob, and NVS's copy-on-write semantics
 * turned that into 19 stale copies in a 24KB partition within one session,
 * forcing constant GC in the SAME partition swarm's own rarely-written state
 * lives in -- see plants.c's top-of-file comment for the full story). RAM
 * cache + mutex layered on top of plants_table.h's pure logic; every
 * mutating call below persists to <storage_base>/plants.bin before
 * returning, via a tmp-file-then-rename() write (rename is atomic on
 * LittleFS). NVS is touched only once, by a one-boot migration in
 * plants_init() that adopts an existing pre-fix NVS blob if plants.bin
 * doesn't exist yet -- steady state never writes NVS.
 *
 * The on-disk blob is an explicit packed mirror struct (format byte 1 +
 * next_id + 16 x {id, in_use:u8, mac[6], mac_valid:u8, name[33]}), never a
 * raw dump of plants_table_t -- the host struct's bool fields and padding
 * are not a stable on-disk shape across compilers/targets. A wrong length
 * or an unrecognised format byte is loudly logged and treated as "start
 * empty" -- this never fails boot. */

/* Init: loads <storage_base>/plants.bin (missing/bad -> empty table, logged;
 * if also absent, a one-boot check adopts a pre-fix NVS blob if one exists),
 * then runs the sensor-keyed one-boot migration (Task 4). Call from main.c
 * after data_core_init() and the littlefs mount, HUB ROLE ONLY (nodes keep
 * no plants). storage_base is "/storage", or NULL when storage/littlefs is
 * unavailable -- persistence then becomes a RAM-only no-op (single WARN
 * here) and plants_delete()'s ring-file cleanup has nothing to remove and is
 * skipped rather than failing; in practice the hub always has storage, so
 * this is a mount-failure fallback, not a normal path. Never fails boot on
 * its own account (any read problem is log-and-continue, defaults to an
 * empty table); the only error this can genuinely return is mutex
 * allocation (ESP_ERR_NO_MEM), which main.c must also log-and-continue past,
 * same as every other storage-adjacent init call there -- ESP_ERROR_CHECK is
 * not appropriate here. */
esp_err_t plants_init(const char *storage_base /* "/storage", or NULL when storage unavailable */);

/* Read-only snapshot for the API/MQTT/UI. Safe to call before plants_init()
 * has run (e.g. a NODE that fell back to its setup portal, which never
 * calls plants_init() -- see plants_init()'s own doc comment): yields an
 * empty plants_table_t rather than touching an uninitialised mutex. */
void plants_snapshot(plants_table_t *out);

/* Mutations (persisting; ESP_ERR_NOT_FOUND for unknown id / INVALID_ARG).
 * Like plants_snapshot() above, every one of these is also safe to call
 * before plants_init() has run -- they answer exactly as if the id given
 * doesn't exist (ESP_ERR_NOT_FOUND, or PLANTS_CREATE_TABLE_FULL from
 * plants_create()), never touching an uninitialised mutex. */
esp_err_t plants_rename(uint8_t id, const char *name);
esp_err_t plants_assign(uint8_t id, const uint8_t *mac_or_null);

/* Takes mac away from whichever plant has it (the user deleted the probe).
 * The plant and its history stay; it shows its last known values. Returns
 * true if a plant had it. Persists like every mutation; a failed write is
 * logged and the RAM table still reflects the change. */
bool      plants_unassign_mac(const uint8_t mac[6]);

/* A plant exists only because the user created it (POST /api/v1/plants):
 * since 1.3.0 nothing in the hub creates one by itself. Up to 1.2.x the
 * sampler, GET /api/v1/plants and the MQTT publisher each gave every live
 * unassigned probe a plant; that filled the plant table and the history
 * storage behind the user's back, and an unassigned probe could not stay
 * unassigned. A new probe now waits, unassigned, until the user assigns it.
 *
 * plants_create() first reserves the new plant's history files
 * (storage_reserve()), under the id the plant will get:
 *   PLANTS_CREATE_OK            *id_out is the new plant's id
 *   PLANTS_CREATE_TABLE_FULL    all PLANTS_MAX slots taken (or uninitialised)
 *   PLANTS_CREATE_STORAGE_FULL  no room for its history files
 * A refusal changes nothing and uses up no id. With storage unavailable
 * (plants_init(NULL)) nothing is reserved and the plant is created as is. */
typedef enum {
    PLANTS_CREATE_OK,
    PLANTS_CREATE_TABLE_FULL,
    PLANTS_CREATE_STORAGE_FULL,
} plants_create_result_t;
plants_create_result_t plants_create(uint8_t *id_out);
esp_err_t plants_delete(uint8_t id);                 /* also deletes P<id> ring files */

/* Probe-less last values: the plant's last history record (ring tail),
 * read via storage_query() (storage.h) over the plant's own P<id>_raw.bin
 * ring -- id-keyed since M8 Task 3, so this works for a plant with no
 * assigned sensor, or one whose probe was unplugged/reassigned elsewhere,
 * exactly the case this function exists to serve (a mac-keyed lookup would
 * have no mac to query by, or would go stale the moment
 * plants_table_assign() moves that mac to a different plant).
 *
 * Cached in RAM after first read (found or not), invalidated only by
 * plants_delete() -- deliberately not refreshed on every call: a probe-less
 * plant's ring is static (nothing appends to it once its probe is gone), so
 * the first scan's result stays correct until the plant itself is deleted.
 * Returns false when the plant has no history (id unknown, no ring file
 * yet, or the ring is empty). Fields use storage.h NONE sentinels. */
bool plants_last_values(uint8_t id, int16_t *temp_dc, uint8_t *moisture,
                        uint32_t *lux, uint16_t *conductivity, uint8_t *battery,
                        uint32_t *epoch_out);
