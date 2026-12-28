#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <signal.h>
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

/* ---- 1.3.0: smaller 15-minute ring, conversion of old files, reservation ---- */

#define OLD_RAW_SLOTS 2880u   /* the 15-minute ring's size up to 1.2.x */

static long file_size(const char *dir, const char *name)
{
    char path[160];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    struct stat st;
    return stat(path, &st) == 0 ? (long)st.st_size : -1;
}

static void tmp_dir(char *out, size_t n)
{
    snprintf(out, n, "/tmp/planthub_storage_XXXXXX");
    assert(mkdtemp(out) != NULL);
    storage_reset_cache();
}

static void rm_dir(const char *dir)
{
    char cmd[160];
    snprintf(cmd, sizeof(cmd), "chmod -R u+w %s; rm -rf %s", dir, dir);
    system(cmd);
}

/* A raw file of `slots` empty (0xFF) slots, with recs[i] at slot (first + i) % slots. */
static void write_old_raw(const char *dir, uint8_t id, uint32_t slots, uint32_t first,
                          const storage_rec_t *recs, uint32_t n)
{
    char path[160];
    raw_path(path, sizeof(path), dir, id);
    FILE *f = fopen(path, "w+b");
    assert(f != NULL);
    storage_rec_t empty;
    memset(&empty, 0xFF, sizeof(empty));
    for (uint32_t i = 0; i < slots; i++) assert(fwrite(&empty, 1, sizeof(empty), f) == sizeof(empty));
    for (uint32_t i = 0; i < n; i++) {
        assert(fseek(f, (long)((first + i) % slots) * (long)sizeof(storage_rec_t), SEEK_SET) == 0);
        assert(fwrite(&recs[i], 1, sizeof(recs[i]), f) == sizeof(recs[i]));
    }
    fclose(f);
}

static int query_all(const char *dir, uint8_t id, storage_tier_t tier, rows_t *rows)
{
    rows->n = 0;
    return storage_query(dir, id, tier, 0, 0xFFFFFFFFu, resolve, NULL, row, rows);
}

/* An old file whose ring has wrapped: the newest 767 survive, in time order. */
static void test_convert_wrapped(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    static storage_rec_t recs[1000];
    for (uint32_t k = 1; k <= 1000; k++) recs[k - 1] = mk(1, 900u * k, (int16_t)k);
    write_old_raw(dir, 9, OLD_RAW_SLOTS, 2500, recs, 1000);

    assert(storage_convert_all(dir) == 1);
    assert(file_size(dir, "P9_raw.bin") == 767 * 16);
    static rows_t rows;
    assert(query_all(dir, 9, STORAGE_TIER_RAW, &rows) == 767);
    assert(rows.epochs[0] == 1000000u + 900u * 234);
    assert(rows.epochs[766] == 1000000u + 900u * 1000);
    for (int i = 1; i < rows.n; i++) assert(rows.epochs[i] > rows.epochs[i - 1]);

    /* the ring keeps working: one more reading replaces the oldest */
    storage_rec_t r = mk(1, 900u * 1001, 5);
    assert(storage_append(dir, 9, STORAGE_TIER_RAW, &r) == 0);
    assert(query_all(dir, 9, STORAGE_TIER_RAW, &rows) == 767);
    assert(rows.epochs[766] == 1000000u + 900u * 1001);
    assert(rows.epochs[0] == 1000000u + 900u * 235);

    /* a second pass has nothing left to do */
    assert(storage_convert_all(dir) == 0);
    rm_dir(dir);
}

/* Readings of two restarts, the later restart sitting in the earlier slots. */
static void test_convert_two_boots(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    storage_rec_t recs[6] = { mk(2, 10, 1), mk(2, 20, 2), mk(2, 30, 3),
                              mk(1, 100, 4), mk(1, 200, 5), mk(1, 300, 6) };
    write_old_raw(dir, 4, OLD_RAW_SLOTS, 0, recs, 6);

    assert(storage_convert_all(dir) == 1);
    static rows_t rows;
    assert(query_all(dir, 4, STORAGE_TIER_RAW, &rows) == 6);
    uint32_t want[6] = { 1000100, 1000200, 1000300, 2000010, 2000020, 2000030 };
    for (int i = 0; i < 6; i++) assert(rows.epochs[i] == want[i]);

    storage_rec_t r = mk(2, 40, 7);
    assert(storage_append(dir, 4, STORAGE_TIER_RAW, &r) == 0);
    assert(query_all(dir, 4, STORAGE_TIER_RAW, &rows) == 7);
    assert(rows.epochs[0] == 1000100 && rows.epochs[6] == 2000040);
    rm_dir(dir);
}

/* A file that already has the new size is left alone. */
static void test_convert_leaves_current(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    storage_rec_t r = mk(1, 100, 1);
    assert(storage_append(dir, 3, STORAGE_TIER_RAW, &r) == 0);
    assert(file_size(dir, "P3_raw.bin") == 767 * 16);
    assert(storage_convert_all(dir) == 0);
    static rows_t rows;
    assert(query_all(dir, 3, STORAGE_TIER_RAW, &rows) == 1 && rows.epochs[0] == 1000100);
    rm_dir(dir);
}

/* Neither old nor new size (an interrupted write, garbage): gone or empty,
 * and the next reading is stored normally. */
static void test_convert_odd_size(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    char path[160];
    raw_path(path, sizeof(path), dir, 4);
    FILE *f = fopen(path, "wb");
    assert(f != NULL);
    char zeros[100] = { 0 };
    assert(fwrite(zeros, 1, sizeof(zeros), f) == sizeof(zeros));
    fclose(f);

    assert(storage_convert_all(dir) == 1);
    storage_rec_t r = mk(1, 100, 1);
    assert(storage_append(dir, 4, STORAGE_TIER_RAW, &r) == 0);
    assert(file_size(dir, "P4_raw.bin") == 767 * 16);
    static rows_t rows;
    assert(query_all(dir, 4, STORAGE_TIER_RAW, &rows) == 1 && rows.epochs[0] == 1000100);
    rm_dir(dir);
}

/* Only P<id>_raw.bin files are touched. */
static void test_convert_ignores_other_files(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    storage_rec_t h = mk(1, 3600, 1);
    assert(storage_append(dir, 3, STORAGE_TIER_HOURLY, &h) == 0);
    const char *others[] = { "plants.bin", "P3_raw.bin.tmp", "Px_raw.bin", "P_raw.bin", "P300_raw.bin" };
    for (unsigned i = 0; i < sizeof(others) / sizeof(others[0]); i++) {
        char path[160];
        snprintf(path, sizeof(path), "%s/%s", dir, others[i]);
        FILE *f = fopen(path, "wb");
        assert(f != NULL);
        assert(fwrite("hello", 1, 5, f) == 5);
        fclose(f);
    }
    assert(storage_convert_all(dir) == 0);
    assert(file_size(dir, "P3_hr.bin") == 720 * 16);
    for (unsigned i = 0; i < sizeof(others) / sizeof(others[0]); i++)
        assert(file_size(dir, others[i]) == 5);
    static rows_t rows;
    assert(query_all(dir, 3, STORAGE_TIER_HOURLY, &rows) == 1);

    assert(storage_convert_all("/nonexistent-planthub-dir") == 0);
    rm_dir(dir);
}

/* A new plant's space is reserved in full, or not at all. */
static void test_reserve(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    /* Each ring fits 3 LittleFS blocks of 4096 bytes. A file's blocks carry
     * the pointers of its block list, so three hold 4096 + 4092 + 4088
     * bytes, not 12288: 768 records would take a fourth block. */
    assert(STORAGE_RAW_CAP == 767 && STORAGE_HOURLY_CAP == 720);
    assert(STORAGE_RAW_CAP * 16 <= 4096 + 4092 + 4088);
    assert(STORAGE_HOURLY_CAP * 16 <= 4096 + 4092 + 4088);

    assert(storage_reserve(dir, 5) == 0);
    assert(file_size(dir, "P5_raw.bin") == 767 * 16);
    assert(file_size(dir, "P5_hr.bin") == 720 * 16);
    static rows_t rows;
    assert(query_all(dir, 5, STORAGE_TIER_RAW, &rows) == 0);   /* reserved, still empty */

    storage_rec_t r = mk(1, 100, 1);
    assert(storage_append(dir, 5, STORAGE_TIER_RAW, &r) == 0);
    assert(storage_reserve(dir, 5) == 0);                      /* again: fine, data kept */
    assert(query_all(dir, 5, STORAGE_TIER_RAW, &rows) == 1);

    assert(storage_reserve("/nonexistent-planthub-dir", 5) == -1);

    /* the second file cannot be created: nothing new is left behind */
    assert(storage_reserve(dir, 6) == 0);
    char path[160];
    snprintf(path, sizeof(path), "%s/P6_hr.bin", dir);
    assert(remove(path) == 0);
    assert(chmod(dir, 0500) == 0);
    assert(storage_reserve(dir, 6) == -1);
    assert(file_size(dir, "P6_hr.bin") == -1);
    assert(chmod(dir, 0700) == 0);
    rm_dir(dir);
}

/* The write that runs out of room can be the last one, when the buffered
 * tail is flushed: the file must not count as reserved then. (On the hub
 * that flush is what takes the file's last block.) */
static void test_reserve_fails_on_the_last_flush(void)
{
    char dir[64]; tmp_dir(dir, sizeof(dir));
    struct rlimit old, lim;
    assert(getrlimit(RLIMIT_FSIZE, &old) == 0);
    signal(SIGXFSZ, SIG_IGN);
    lim = old;
    lim.rlim_cur = (rlim_t)STORAGE_RAW_CAP * 16 - 1;   /* one byte short of the 15-minute file */
    assert(setrlimit(RLIMIT_FSIZE, &lim) == 0);
    int rc = storage_reserve(dir, 8);
    assert(setrlimit(RLIMIT_FSIZE, &old) == 0);

    assert(rc == -1);
    assert(file_size(dir, "P8_raw.bin") == -1);
    assert(file_size(dir, "P8_hr.bin") == -1);
    rm_dir(dir);
}

/* A new plant must leave room to work in: every later write needs free
 * blocks, so a plant that takes the last ones stops all history again. */
static void test_room_left(void)
{
    assert(STORAGE_MIN_FREE_BYTES == 8 * 4096);
    assert(storage_room_left(786432, 786432 - 8 * 4096) == true);       /* exactly the margin */
    assert(storage_room_left(786432, 786432 - 8 * 4096 + 1) == false);
    assert(storage_room_left(786432, 786432) == false);                 /* full */
    assert(storage_room_left(786432, 800000) == false);                 /* used > total: no room */
    assert(storage_room_left(786432, 400000) == true);
}

int main(void)
{
    test_merge_newer();
    test_reserve_fails_on_the_last_flush();
    test_room_left();
    test_convert_wrapped();
    test_convert_two_boots();
    test_convert_leaves_current();
    test_convert_odd_size();
    test_convert_ignores_other_files();
    test_reserve();
    storage_reset_cache();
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
