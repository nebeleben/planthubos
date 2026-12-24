#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "storage.h"

static const uint8_t PLANT_ID = 7;

static storage_rec_t mk(uint16_t boot, uint32_t rel, int16_t temp)
{
    storage_rec_t r;
    memset(&r, 0xFF, sizeof(r));           /* all absent markers */
    r.boot_id = boot; r.rel_s = rel; r.temp_dc = temp;
    return r;
}

/* resolver: boot 1 offset 1000000, boot 2 offset 2000000, boot 3 unknown */
static bool resolve(void *rctx, uint16_t boot, uint32_t rel, uint32_t *out)
{
    (void)rctx;
    if (boot == 1) { *out = 1000000u + rel; return true; }
    if (boot == 2) { *out = 2000000u + rel; return true; }
    return false;
}

typedef struct { uint32_t epochs[4000]; int n; } rows_t;
static void row(void *ctx, uint32_t epoch, const storage_rec_t *rec)
{
    rows_t *r = ctx;
    (void)rec;
    r->epochs[r->n++] = epoch;
}

/* mirrors storage.c's private tier_path() naming scheme, for poking a raw
 * ring file directly in the torn-write guard test below */
static void raw_path(char *out, size_t n, const char *dir, uint8_t plant_id)
{
    snprintf(out, n, "%s/P%u_raw.bin", dir, plant_id);
}

/* storage_rec_merge_newer(): newest present value per field. After a reboot
 * the hub writes records with only the values heard so far (one MiFlora
 * advert = one value), so the newest record alone can be incomplete. */
static void test_merge_newer(void)
{
    storage_rec_t acc = storage_rec_none();
    assert(acc.temp_dc == STORAGE_TEMP_NONE && acc.moisture_pct == STORAGE_U8_NONE &&
           acc.lux == STORAGE_LUX_NONE && acc.conductivity_us == STORAGE_U16_NONE &&
           acc.battery_pct == STORAGE_U8_NONE);

    storage_rec_t full = { .boot_id = 1, .rel_s = 100, .temp_dc = 57, .moisture_pct = 28,
                           .battery_pct = 90, .lux = 372, .conductivity_us = 194 };
    storage_rec_t lux_only = storage_rec_none();
    lux_only.boot_id = 2; lux_only.rel_s = 30; lux_only.lux = 410;

    storage_rec_merge_newer(&acc, &full);      /* rows arrive oldest first */
    storage_rec_merge_newer(&acc, &lux_only);
    assert(acc.lux == 410);                    /* newer value wins */
    assert(acc.temp_dc == 57 && acc.moisture_pct == 28 && acc.conductivity_us == 194 && acc.battery_pct == 90);
    assert(acc.boot_id == 2 && acc.rel_s == 30);   /* position of the newest row */

    storage_rec_t zero = storage_rec_none();   /* 0 is a real value, not "none" */
    zero.moisture_pct = 0; zero.temp_dc = 0; zero.lux = 0;
    storage_rec_merge_newer(&acc, &zero);
    assert(acc.moisture_pct == 0 && acc.temp_dc == 0 && acc.lux == 0 && acc.conductivity_us == 194);
}

int main(void)
{
    test_merge_newer();
    char dir[] = "/tmp/planthub_storage_XXXXXX";
    assert(mkdtemp(dir) != NULL);
    assert(sizeof(storage_rec_t) == 16);

    rows_t rows;

    /* append 3 records across two boots, query all */
    storage_rec_t r1 = mk(1, 100, 210), r2 = mk(1, 1000, 220), r3 = mk(2, 50, 230);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_RAW, &r1) == 0);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_RAW, &r2) == 0);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_RAW, &r3) == 0);

    rows.n = 0;
    assert(storage_query(dir, PLANT_ID, STORAGE_TIER_RAW, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == 3);
    assert(rows.n == 3);
    assert(rows.epochs[0] == 1000100 && rows.epochs[1] == 1001000 && rows.epochs[2] == 2000050);

    /* range filter */
    rows.n = 0;
    assert(storage_query(dir, PLANT_ID, STORAGE_TIER_RAW, 1000500, 1999999, resolve, NULL, row, &rows) == 1);
    assert(rows.epochs[0] == 1001000);

    /* unresolvable boot skipped */
    storage_rec_t r4 = mk(3, 10, 240);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_RAW, &r4) == 0);
    rows.n = 0;
    assert(storage_query(dir, PLANT_ID, STORAGE_TIER_RAW, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == 3);

    /* write-position recovery after "reboot" (cache reset): next append lands after r4 */
    storage_reset_cache();
    storage_rec_t r5 = mk(3, 20, 250);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_RAW, &r5) == 0);

    /* hourly tier is a separate file with its own capacity */
    storage_rec_t h1 = mk(1, 0, 215);
    assert(storage_append(dir, PLANT_ID, STORAGE_TIER_HOURLY, &h1) == 0);
    rows.n = 0;
    assert(storage_query(dir, PLANT_ID, STORAGE_TIER_HOURLY, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == 1);

    /* wraparound: fill the hourly ring past capacity; oldest overwritten, order preserved */
    for (uint32_t i = 1; i <= STORAGE_HOURLY_CAP + 10; i++) {
        storage_rec_t h = mk(2, i * 3600, 200);
        assert(storage_append(dir, PLANT_ID, STORAGE_TIER_HOURLY, &h) == 0);
    }
    rows.n = 0;
    assert(storage_query(dir, PLANT_ID, STORAGE_TIER_HOURLY, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == STORAGE_HOURLY_CAP);
    for (int i = 1; i < rows.n; i++) assert(rows.epochs[i] > rows.epochs[i - 1]);
    assert(rows.epochs[rows.n - 1] == 2000000u + (STORAGE_HOURLY_CAP + 10) * 3600);

    /* torn-write guard: a garbage 16-byte record (implausible rel_s) must
     * not misdirect the write cursor and must be skipped on query, with the
     * genuine records still emitted in order */
    const uint8_t PLANT_ID2 = 42;
    storage_rec_t g1 = mk(1, 100, 210);
    assert(storage_append(dir, PLANT_ID2, STORAGE_TIER_RAW, &g1) == 0);

    char raw_file[160];
    raw_path(raw_file, sizeof(raw_file), dir, PLANT_ID2);
    FILE *gf = fopen(raw_file, "r+b");
    assert(gf != NULL);
    uint8_t garbage[16];
    memset(garbage, 0xAB, sizeof(garbage));
    assert(fseek(gf, 5 * (long)sizeof(storage_rec_t), SEEK_SET) == 0);
    assert(fwrite(garbage, 1, sizeof(garbage), gf) == sizeof(garbage));
    fclose(gf);

    storage_reset_cache();
    storage_rec_t g2 = mk(1, 200, 220);
    assert(storage_append(dir, PLANT_ID2, STORAGE_TIER_RAW, &g2) == 0);

    rows.n = 0;
    assert(storage_query(dir, PLANT_ID2, STORAGE_TIER_RAW, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == 2);
    assert(rows.n == 2);
    assert(rows.epochs[0] == 1000100 && rows.epochs[1] == 1000200);
    for (int i = 1; i < rows.n; i++) assert(rows.epochs[i] > rows.epochs[i - 1]);

    /* storage_drop(): CACHE_SLOTS exhaustion + reuse (M8 Task 6 review fix
     * -- MEDIUM 3a). Ids are never reused (plants_table.h), so without
     * storage_drop() a deleted plant's cache slot(s) sit claimed forever;
     * fill every one of the 32 slots (16 distinct plant ids x 2 tiers),
     * confirm a 17th distinct id has nowhere to go (the "kills ALL future
     * appends" failure mode the review found), then storage_drop() one busy
     * id and confirm a DIFFERENT plant id's append now succeeds by reusing
     * the freed slot. */
    storage_reset_cache();
    for (uint8_t pid = 100; pid < 100 + 16; pid++) {
        storage_rec_t r = mk(1, 1, 111);
        assert(storage_append(dir, pid, STORAGE_TIER_RAW, &r) == 0);
        assert(storage_append(dir, pid, STORAGE_TIER_HOURLY, &r) == 0);
    }
    storage_rec_t over = mk(1, 1, 111);
    assert(storage_append(dir, 200, STORAGE_TIER_RAW, &over) == -1);

    storage_drop(100);   /* frees plant 100's raw + hourly slots */
    assert(storage_append(dir, 200, STORAGE_TIER_RAW, &over) == 0);

    /* storage_drop() only touches the cache, never the on-disk file: plant
     * 100's earlier raw record is still there, untouched by the drop. */
    rows.n = 0;
    assert(storage_query(dir, 100, STORAGE_TIER_RAW, 0, 0xFFFFFFFFu, resolve, NULL, row, &rows) == 1);
    assert(rows.epochs[0] == 1000001);

    /* dropping an id with no cached slot at all is a safe no-op */
    storage_drop(250);

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
    system(cmd);
    printf("test_storage: OK\n");
    return 0;
}
