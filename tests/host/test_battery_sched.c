#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battery_sched.h"

/* A deleted probe is no longer polled; heard again, it starts from scratch. */
static void test_forget(void)
{
    batt_entry_t tab[BATT_MAX_SENSORS];
    memset(tab, 0, sizeof tab);
    uint8_t a[6] = {1,2,3,4,5,6}, b[6] = {7,7,7,7,7,7}, addr[6] = {6,5,4,3,2,1};
    batt_sched_seen(tab, a, 0, addr, 1000);
    batt_sched_seen(tab, b, 0, addr, 1000);
    tab[0].last_ok_s = 900; tab[0].last_attempt_s = 900;   /* a was polled before */
    tab[1].last_ok_s = 1000; tab[1].last_attempt_s = 1000; /* b is not due */

    assert(batt_sched_forget(tab, a) == true);
    assert(!tab[0].in_use);
    assert(batt_sched_pick(tab, 1000 + BATT_POLL_INTERVAL_S - 100) == -1);   /* a's slot is never picked */
    assert(tab[1].in_use && tab[1].last_ok_s == 1000);                       /* b untouched */
    assert(batt_sched_forget(tab, a) == false);

    batt_sched_seen(tab, a, 0, addr, 5000);
    assert(tab[0].in_use && tab[0].last_ok_s == 0 && tab[0].last_attempt_s == 0);
    assert(batt_sched_pick(tab, 5000) == 0);
}

/* A hub always polls; a node only when it has a hub, is always-on and is
 * not being updated. */
static void test_may_poll(void)
{
    for (int p = 0; p < 2; p++)
        for (int a = 0; a < 2; a++)
            for (int o = 0; o < 2; o++)
                assert(batt_sched_may_poll(false, p, a, o) == true);
    assert(batt_sched_may_poll(true, true,  true,  false) == true);
    assert(batt_sched_may_poll(true, true,  true,  true)  == false);
    assert(batt_sched_may_poll(true, true,  false, false) == false);
    assert(batt_sched_may_poll(true, true,  false, true)  == false);
    /* a node still searching for its hub, or back in the portal after a
     * failed pairing: nobody to send the value to, and the search needs
     * the radio */
    assert(batt_sched_may_poll(true, false, true,  false) == false);
    assert(batt_sched_may_poll(true, false, true,  true)  == false);
    assert(batt_sched_may_poll(true, false, false, false) == false);
}

int main(void)
{
    test_forget();
    test_may_poll();
    batt_entry_t tab[BATT_MAX_SENSORS];
    memset(tab, 0, sizeof tab);
    uint8_t mac[6] = {1,2,3,4,5,6}, addr[6] = {6,5,4,3,2,1};
    uint8_t mac2[6] = {9,9,9,9,9,9};

    /* empty table: nothing due */
    assert(batt_sched_pick(tab, 1000) == -1);

    /* seen -> due immediately (never polled) */
    batt_sched_seen(tab, mac, 0, addr, 1000);
    assert(tab[0].in_use && tab[0].addr_val[0] == 6);
    assert(batt_sched_pick(tab, 1000) == 0);

    /* stale sighting (>300s) -> not due */
    assert(batt_sched_pick(tab, 1400) == -1);

    /* re-seen refreshes, same slot (no duplicate) */
    batt_sched_seen(tab, mac, 0, addr, 1500);
    assert(!tab[1].in_use);
    assert(batt_sched_pick(tab, 1500) == 0);

    /* failed attempt backs off for BATT_RETRY_INTERVAL_S */
    tab[0].last_attempt_s = 1500;
    assert(batt_sched_pick(tab, 1600) == -1);
    batt_sched_seen(tab, mac, 0, addr, 1500 + BATT_RETRY_INTERVAL_S);
    assert(batt_sched_pick(tab, 1500 + BATT_RETRY_INTERVAL_S) == 0);

    /* success backs off for BATT_POLL_INTERVAL_S */
    tab[0].last_ok_s = 5000; tab[0].last_attempt_s = 5000;
    batt_sched_seen(tab, mac, 0, addr, 6000);
    assert(batt_sched_pick(tab, 6000) == -1);
    uint32_t due = 5000 + BATT_POLL_INTERVAL_S;
    batt_sched_seen(tab, mac, 0, addr, due);
    assert(batt_sched_pick(tab, due) == 0);

    /* most-overdue wins: never-polled beats polled-long-ago */
    batt_sched_seen(tab, mac2, 0, addr, due);
    assert(batt_sched_pick(tab, due) == 1);

    printf("test_battery_sched: OK\n");
    return 0;
}
