#pragma once
#include "hub_hostname.h"
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef struct {
    char ssid[33];
    char password[65];
} wifi_creds_t;

esp_err_t app_config_init(void);
bool      app_config_get_wifi(wifi_creds_t *out);
esp_err_t app_config_set_wifi(const wifi_creds_t *c);   /* ESP_ERR_INVALID_ARG if invalid */
esp_err_t app_config_clear_wifi(void);
void      app_config_hub_name(char out[16]);            /* operator-set name, else "PlantHub-XXXX" */
void      app_config_hub_id(char out[HUB_ID_LEN + 1]);  /* permanent id, see hub_hostname.h */
esp_err_t app_config_set_hub_name(const char *name);    /* [A-Za-z0-9_-]{0,15}; "" = back to default */
esp_err_t app_config_set_sensor_name(const uint8_t mac[6], const char *name);
bool      app_config_get_sensor_name(const uint8_t mac[6], char out[33]);
esp_err_t app_config_clear_sensor_name(const uint8_t mac[6]);   /* erase; == set_sensor_name(mac, "") */

/* Rapid power-cycle WiFi reset (see power_reset.c). Call once from
 * app_main(), immediately after app_config_init() -- the increment must
 * land before any slow init so a user yanking power every ~2 seconds
 * still advances the counter. */
void power_cycle_reset_start(void);

/* True when THIS boot crossed the power-cycle threshold. For main.c only:
 * a node's reset needs swarm state cleared too, which app_config cannot
 * reach -- main.c checks this after swarm_store_init() and finishes the
 * job there (role-aware: hubs stay wifi-only). */
bool power_cycle_reset_triggered(void);
