#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Ring sizes, in records of 16 bytes. Both files are written at full size
 * when they are created, so a plant's cost is fixed from its first reading:
 *   15-minute ring: 767 records =  8 days = 12272 bytes = 3 LittleFS blocks
 *   hourly ring:    720 records = 30 days = 11520 bytes = 3 LittleFS blocks
 * 6 blocks of 4 KB per plant; 16 plants take 96 of the 192 blocks of the
 * 768 KB data partition. Up to 1.2.x the 15-minute ring held 2880 records
 * (30 days, 12 blocks): only 12 plants fit, and a full partition stopped
 * every write, because LittleFS needs a free block to change a file. No
 * client reads 15-minute data older than 48 hours. storage_convert_all()
 * shrinks the old files.
 *
 * 767, not 768 (8 days less one reading): the blocks of a LittleFS file
 * also hold the pointers of its block list, so three blocks carry
 * 4096 + 4092 + 4088 = 12276 bytes. 768 records (12288 bytes) would take a
 * fourth block per plant for one reading. */
#define STORAGE_RAW_CAP     767
#define STORAGE_HOURLY_CAP  720

#define STORAGE_TEMP_NONE   INT16_MIN
#define STORAGE_U8_NONE     0xFF
#define STORAGE_LUX_NONE    0xFFFFFFFFu
#define STORAGE_U16_NONE    0xFFFF

typedef struct __attribute__((packed)) {
    uint16_t boot_id;          /* 0xFFFF = empty slot */
    uint32_t rel_s;            /* uptime seconds at sample time */
    int16_t  temp_dc;
    uint8_t  moisture_pct;
    uint8_t  battery_pct;
    uint32_t lux;
    uint16_t conductivity_us;
} storage_rec_t;               /* exactly 16 bytes */

/* A record with every value "none" (boot_id/rel_s 0). */
storage_rec_t storage_rec_none(void);

/* Fold a newer record into acc, value by value: each value present in newer
 * (not the STORAGE_*_NONE marker) replaces acc's; boot_id/rel_s follow newer.
 * Feeding rows oldest first leaves the newest present value per field --
 * after a reboot the newest record alone can hold just one value. */
void storage_rec_merge_newer(storage_rec_t *acc, const storage_rec_t *newer);

typedef enum { STORAGE_TIER_RAW, STORAGE_TIER_HOURLY } storage_tier_t;

typedef bool (*storage_resolve_fn)(void *rctx, uint16_t boot_id, uint32_t rel_s, uint32_t *epoch_out);
typedef void (*storage_row_fn)(void *ctx, uint32_t epoch, const storage_rec_t *rec);

int  storage_append(const char *base, uint8_t plant_id, storage_tier_t tier, const storage_rec_t *rec);
int  storage_query(const char *base, uint8_t plant_id, storage_tier_t tier,
                   uint32_t from_epoch, uint32_t to_epoch,
                   storage_resolve_fn resolve, void *rctx,
                   storage_row_fn row, void *ctx);
void storage_reset_cache(void);

/* Creates both ring files of plant_id at full size, so that a plant either
 * has room for all its history or does not exist. An existing file is kept
 * as it is. Returns 0, or -1 when a file could not be created (no space):
 * a file this call created is then removed again. */
int  storage_reserve(const char *base, uint8_t plant_id);

/* What must stay free after a new plant's files are reserved: 8 LittleFS
 * blocks. Every later write needs free blocks (LittleFS never changes a
 * block in place, and changing one record rewrites the file's blocks from
 * there to its end, up to 3), so a plant that takes the last ones would
 * stop every plant's history. total/used are the partition's sizes in
 * bytes. */
#define STORAGE_MIN_FREE_BYTES (8u * 4096u)
bool storage_room_left(size_t total_bytes, size_t used_bytes);

/* One-time conversion after an update from 1.2.x: rewrites every
 * P<id>_raw.bin in base whose size is not STORAGE_RAW_CAP records, keeping
 * its newest readings (at most STORAGE_RAW_CAP), oldest first from slot 0.
 * Other files are not touched. Call it once at start, before anything else
 * writes to the partition: it is what frees a full one.
 *
 * The old file is removed before the new one is written, because a full
 * partition has no room for both. Losing power in between loses that plant's
 * 15-minute readings; its hourly file is untouched. Freeing the space has
 * priority over keeping the readings: a file that cannot be read, or whose
 * readings cannot be held in memory (12 KB), is removed.
 *
 * Returns the number of files rewritten or removed; 0 when there was
 * nothing to do or base cannot be listed. */
int  storage_convert_all(const char *base);

/* Frees plant_id's write-cursor cache slot(s) (both tiers, if present) for
 * reuse by a different plant id. Plant ids are never reused (plants_table.h)
 * and the per-tier cache is small and fixed-size (CACHE_SLOTS, storage.c) --
 * without this, deleting a plant would permanently strand its slot(s), and
 * repeated create/delete cycles past CACHE_SLOTS/2 distinct ids would
 * eventually leave no free slot for ANY plant's appends, live or not (a
 * cache_get() miss returns NULL, and storage_append() then fails outright).
 * Does NOT touch the on-disk ring files themselves -- callers that also
 * want those gone (e.g. plants_delete()) remove them separately; a later
 * storage_append() for the same id (which shouldn't happen, ids aren't
 * reused, but is harmless if it somehow did) would simply re-scan the file
 * for its write cursor, same as after storage_reset_cache(). Safe to call
 * for an id with no cached slot (a plant that never appended anything) --
 * a no-op. */
void storage_drop(uint8_t plant_id);
