#include "storage.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EMPTY_BOOT 0xFFFF
#define REC_SZ ((long)sizeof(storage_rec_t))
#define CACHE_SLOTS 32   /* 16 sensors x 2 tiers */

typedef struct {
    bool used;
    uint8_t plant_id;
    storage_tier_t tier;
    uint32_t next_idx;   /* next slot to write */
} cache_t;

static cache_t s_cache[CACHE_SLOTS];

void storage_reset_cache(void) { memset(s_cache, 0, sizeof(s_cache)); }

void storage_drop(uint8_t plant_id)
{
    for (int i = 0; i < CACHE_SLOTS; i++) {
        if (s_cache[i].used && s_cache[i].plant_id == plant_id) {
            s_cache[i].used = false;
        }
    }
}

static uint32_t tier_cap(storage_tier_t t) { return t == STORAGE_TIER_RAW ? STORAGE_RAW_CAP : STORAGE_HOURLY_CAP; }

static void tier_path(char *out, size_t n, const char *base, uint8_t plant_id, storage_tier_t t)
{
    snprintf(out, n, "%s/P%u_%s.bin", base, plant_id,
             t == STORAGE_TIER_RAW ? "raw" : "hr");
}

/* strictly-newer comparison on the (boot_id, rel_s) total order */
static bool newer(uint16_t b1, uint32_t r1, uint16_t b2, uint32_t r2)
{
    return b1 != b2 ? b1 > b2 : r1 > r2;
}

/* littlefs's copy-on-write commit semantics are the primary defense against
 * torn 16-byte record writes on-target; this check is belt-and-braces for
 * other filesystems (host tests) and any residual corruption. A torn write
 * can leave a slot with a non-empty boot_id but garbage rel_s, which would
 * otherwise win the (boot_id, rel_s) newest-comparison and misplace the
 * write cursor. */
static bool rec_plausible(const storage_rec_t *r)
{
    return r->boot_id != EMPTY_BOOT && r->rel_s != 0xFFFFFFFFu && r->rel_s < 320000000u; /* ~10y uptime ceiling */
}

static cache_t *cache_get(uint8_t plant_id, storage_tier_t tier)
{
    cache_t *free_slot = NULL;
    for (int i = 0; i < CACHE_SLOTS; i++) {
        if (s_cache[i].used && s_cache[i].tier == tier && s_cache[i].plant_id == plant_id)
            return &s_cache[i];
        if (!s_cache[i].used && !free_slot) free_slot = &s_cache[i];
    }
    return free_slot;   /* caller initializes; NULL if cache exhausted */
}

/* Scan the file for the newest record; returns the slot AFTER it (next write). */
static uint32_t scan_next_idx(FILE *f, uint32_t cap)
{
    storage_rec_t rec;
    uint32_t newest_idx = 0;
    uint16_t nb = EMPTY_BOOT; uint32_t nr = 0;
    bool any = false;
    fseek(f, 0, SEEK_SET);
    for (uint32_t i = 0; i < cap; i++) {
        if (fread(&rec, 1, sizeof(rec), f) != sizeof(rec)) break;
        if (!rec_plausible(&rec)) continue;
        if (!any || newer(rec.boot_id, rec.rel_s, nb, nr)) {
            any = true; nb = rec.boot_id; nr = rec.rel_s; newest_idx = i;
        }
    }
    return any ? (newest_idx + 1) % cap : 0;
}

static FILE *open_or_create(const char *path, uint32_t cap)
{
    FILE *f = fopen(path, "r+b");
    if (f) return f;
    f = fopen(path, "w+b");
    if (!f) return NULL;
    uint8_t block[256];
    memset(block, 0xFF, sizeof(block));
    long total = (long)cap * REC_SZ;
    for (long off = 0; off < total; off += (long)sizeof(block)) {
        long n = total - off < (long)sizeof(block) ? total - off : (long)sizeof(block);
        if (fwrite(block, 1, (size_t)n, f) != (size_t)n) {
            /* Partial preallocation (e.g. ENOSPC): leaving the short file
             * behind would make later appends fseek past EOF and create
             * dead zero-filled slots, so remove it and let the caller retry
             * from scratch. */
            fclose(f);
            remove(path);
            return NULL;
        }
    }
    /* The tail of the file is still in the stdio buffer here, and writing
     * it out is what takes the file's last block: a full partition fails
     * at this flush, not in the loop above. Unchecked, the caller would
     * hold a file that is not there. */
    if (fflush(f) != 0) {
        fclose(f);
        remove(path);
        return NULL;
    }
    return f;
}

bool storage_room_left(size_t total_bytes, size_t used_bytes)
{
    return used_bytes <= total_bytes && total_bytes - used_bytes >= STORAGE_MIN_FREE_BYTES;
}

static bool file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

int storage_reserve(const char *base, uint8_t plant_id)
{
    static const storage_tier_t tiers[] = { STORAGE_TIER_RAW, STORAGE_TIER_HOURLY };
    char path[2][128];
    bool created[2] = { false, false };

    for (int t = 0; t < 2; t++) {
        tier_path(path[t], sizeof(path[t]), base, plant_id, tiers[t]);
        bool existed = file_exists(path[t]);
        FILE *f = open_or_create(path[t], tier_cap(tiers[t]));
        if (!f) {
            /* open_or_create() has already removed its own partial file */
            for (int u = 0; u < t; u++)
                if (created[u]) remove(path[u]);
            return -1;
        }
        created[t] = !existed;
        if (fclose(f) != 0) {
            for (int u = 0; u <= t; u++)
                if (created[u]) remove(path[u]);
            return -1;
        }
    }
    return 0;
}

/* Rewrites one 15-minute file of any size as a ring of STORAGE_RAW_CAP
 * records. See storage_convert_all() in storage.h for the order of steps
 * and what is given up when one of them fails. */
static void convert_raw_file(const char *path, long size)
{
    uint32_t slots = (uint32_t)(size / REC_SZ);
    size_t new_bytes = (size_t)STORAGE_RAW_CAP * (size_t)REC_SZ;
    storage_rec_t *keep = NULL;
    uint32_t kept = 0;

    FILE *f = slots > 0 ? fopen(path, "rb") : NULL;
    if (f) keep = malloc(new_bytes);
    if (keep) {
        memset(keep, 0xFF, new_bytes);

        /* pass 1: how many readings, and where the newest sits */
        storage_rec_t rec;
        uint32_t total = 0, newest_idx = 0;
        uint16_t nb = EMPTY_BOOT; uint32_t nr = 0;
        for (uint32_t i = 0; i < slots; i++) {
            if (fread(&rec, 1, sizeof(rec), f) != sizeof(rec)) break;
            if (!rec_plausible(&rec)) continue;
            if (total == 0 || newer(rec.boot_id, rec.rel_s, nb, nr)) {
                nb = rec.boot_id; nr = rec.rel_s; newest_idx = i;
            }
            total++;
        }

        /* pass 2: ring order (the oldest sits right after the newest, the
         * order storage_query() reads in), skipping all but the newest */
        uint32_t start = total ? (newest_idx + 1) % slots : 0;
        uint32_t skip = total > STORAGE_RAW_CAP ? total - STORAGE_RAW_CAP : 0;
        uint32_t seen = 0;
        for (uint32_t k = 0; k < slots && total > 0; k++) {
            uint32_t i = (start + k) % slots;
            if ((k == 0 || i == 0) && fseek(f, (long)i * REC_SZ, SEEK_SET) != 0) break;
            if (fread(&rec, 1, sizeof(rec), f) != sizeof(rec)) break;
            if (!rec_plausible(&rec)) continue;
            if (seen++ < skip) continue;
            if (kept < STORAGE_RAW_CAP) keep[kept++] = rec;
        }
    }
    if (f) fclose(f);

    remove(path);   /* first: a full partition has no room for both files */
    if (keep && kept > 0) {
        /* "wb" also empties the file should the remove above have failed */
        FILE *out = fopen(path, "wb");
        bool ok = out && fwrite(keep, 1, new_bytes, out) == new_bytes;
        if (out && fclose(out) != 0) ok = false;
        if (!ok) remove(path);   /* no short file: appends would write past its end */
    }
    free(keep);
}

int storage_convert_all(const char *base)
{
    DIR *d = opendir(base);
    if (!d) return 0;

    /* Collect first, convert after: files are removed and created below,
     * which must not happen under an open directory listing. Both buffers
     * are static: this runs once, on the main task at start, whose stack is
     * small (3.5 KB) and already carries the filesystem's own frames. */
    static bool is_raw[256];
    static char path[128];
    memset(is_raw, 0, sizeof(is_raw));
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        unsigned id = 0;
        int used = 0;
        if (sscanf(e->d_name, "P%3u_raw.bin%n", &id, &used) != 1) continue;
        if (used == 0 || e->d_name[used] != '\0' || id < 1 || id > 255) continue;
        /* exact name only: rejects "P007_raw.bin" and the like */
        char expect[24];
        snprintf(expect, sizeof(expect), "P%u_raw.bin", id);
        if (strcmp(expect, e->d_name) == 0) is_raw[id] = true;
    }
    closedir(d);

    int converted = 0;
    for (unsigned id = 1; id <= 255; id++) {
        if (!is_raw[id]) continue;
        tier_path(path, sizeof(path), base, (uint8_t)id, STORAGE_TIER_RAW);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        long size = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
        fclose(f);
        if (size == (long)STORAGE_RAW_CAP * REC_SZ) continue;

        convert_raw_file(path, size < 0 ? 0 : size);
        storage_drop((uint8_t)id);
        converted++;
    }
    return converted;
}

int storage_append(const char *base, uint8_t plant_id, storage_tier_t tier, const storage_rec_t *rec)
{
    uint32_t cap = tier_cap(tier);
    char path[128];
    tier_path(path, sizeof(path), base, plant_id, tier);

    FILE *f = open_or_create(path, cap);
    if (!f) return -1;

    cache_t *c = cache_get(plant_id, tier);
    if (!c) { fclose(f); return -1; }
    if (!c->used) {
        c->used = true;
        c->plant_id = plant_id;
        c->tier = tier;
        c->next_idx = scan_next_idx(f, cap);
    }

    if (fseek(f, (long)c->next_idx * REC_SZ, SEEK_SET) != 0 ||
        fwrite(rec, 1, sizeof(*rec), f) != sizeof(*rec)) {
        fclose(f);
        return -1;
    }
    /* A record that did not reach the file is not stored: on a full
     * partition the write above only fills the buffer and it is this close
     * that fails. Up to 1.2.x the result was ignored, which is why a full
     * hub stopped recording without a word in its log. */
    if (fclose(f) != 0) return -1;
    c->next_idx = (c->next_idx + 1) % cap;
    return 0;
}

int storage_query(const char *base, uint8_t plant_id, storage_tier_t tier,
                  uint32_t from_epoch, uint32_t to_epoch,
                  storage_resolve_fn resolve, void *rctx,
                  storage_row_fn row, void *ctx)
{
    uint32_t cap = tier_cap(tier);
    char path[128];
    tier_path(path, sizeof(path), base, plant_id, tier);

    FILE *f = fopen(path, "rb");
    if (!f) return 0;   /* no data yet */

    /* ring order: oldest record sits right after the newest */
    uint32_t start = scan_next_idx(f, cap);   /* == oldest slot (or 0) */
    storage_rec_t rec;
    int emitted = 0;
    for (uint32_t k = 0; k < cap; k++) {
        uint32_t i = (start + k) % cap;
        if (fseek(f, (long)i * REC_SZ, SEEK_SET) != 0) break;
        if (fread(&rec, 1, sizeof(rec), f) != sizeof(rec)) break;
        if (!rec_plausible(&rec)) continue;
        uint32_t epoch;
        if (!resolve(rctx, rec.boot_id, rec.rel_s, &epoch)) continue;
        if (epoch < from_epoch || epoch > to_epoch) continue;
        row(ctx, epoch, &rec);
        emitted++;
    }
    fclose(f);
    return emitted;
}

storage_rec_t storage_rec_none(void)
{
    storage_rec_t r = { .boot_id = 0, .rel_s = 0, .temp_dc = STORAGE_TEMP_NONE,
                        .moisture_pct = STORAGE_U8_NONE, .battery_pct = STORAGE_U8_NONE,
                        .lux = STORAGE_LUX_NONE, .conductivity_us = STORAGE_U16_NONE };
    return r;
}

void storage_rec_merge_newer(storage_rec_t *acc, const storage_rec_t *newer)
{
    acc->boot_id = newer->boot_id;
    acc->rel_s = newer->rel_s;
    if (newer->temp_dc != STORAGE_TEMP_NONE)         acc->temp_dc = newer->temp_dc;
    if (newer->moisture_pct != STORAGE_U8_NONE)      acc->moisture_pct = newer->moisture_pct;
    if (newer->battery_pct != STORAGE_U8_NONE)       acc->battery_pct = newer->battery_pct;
    if (newer->lux != STORAGE_LUX_NONE)              acc->lux = newer->lux;
    if (newer->conductivity_us != STORAGE_U16_NONE)  acc->conductivity_us = newer->conductivity_us;
}
