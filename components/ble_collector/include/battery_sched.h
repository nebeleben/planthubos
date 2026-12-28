/* battery_sched.h — no ESP includes */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define BATT_MAX_SENSORS   16
#define BATT_POLL_INTERVAL_S (24u * 3600u)   /* per sensor */
#define BATT_RETRY_INTERVAL_S (3600u)        /* after a failed attempt */

typedef struct {
    bool     in_use;
    uint8_t  mac[6];
    uint8_t  addr_type;        /* NimBLE ble_addr_t.type captured at scan time */
    uint8_t  addr_val[6];      /* ble_addr_t.val — NOT necessarily mac byte order */
    uint32_t last_seen_s;      /* uptime seconds, updated on every direct sighting */
    uint32_t last_ok_s;        /* 0 = never polled successfully */
    uint32_t last_attempt_s;   /* 0 = never attempted */
} batt_entry_t;

/* Record/update a directly-heard sensor (called from the scan path). */
void batt_sched_seen(batt_entry_t *tab, const uint8_t mac[6],
                     uint8_t addr_type, const uint8_t addr_val[6], uint32_t now_s);

/* Pick the most-overdue entry that is due at now_s, or -1.
 * Due = (last_ok_s == 0 || now_s - last_ok_s >= BATT_POLL_INTERVAL_S)
 *   AND (last_attempt_s == 0 || now_s - last_attempt_s >= BATT_RETRY_INTERVAL_S)
 *   AND (now_s - last_seen_s <= 300)   // heard directly in the last 5 min
 * Most-overdue = smallest last_ok_s (never-polled entries, last_ok_s==0, win). */
int  batt_sched_pick(const batt_entry_t *tab, uint32_t now_s);

/* Forgets a probe the user deleted: its entry is cleared, so it is no longer
 * polled and its slot is free. Heard again, it starts as never polled.
 * Returns true if there was an entry. */
bool batt_sched_forget(batt_entry_t *tab, const uint8_t mac[6]);

/* May this device start a battery poll now? Asked before every attempt.
 * A hub always may. A node may when it has a hub, runs always-on and is not
 * receiving a firmware update from that hub:
 *  - a node without a hub (searching for one, or back in the portal after a
 *    failed pairing) has nobody to send the value to, and the search needs
 *    the radio;
 *  - a battery-mode node is awake for 30 s per wake, less than one
 *    connection attempt may take, and every extra second awake costs its
 *    own battery -- it relays readings without battery levels;
 *  - a firmware update needs the node's one radio for itself. */
bool batt_sched_may_poll(bool is_node, bool node_paired, bool node_always_on, bool node_ota_active);
