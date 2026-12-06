// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Printer pairing data plus the Wi-Fi credentials Vibe Mode provisioned. */

typedef struct {
    char ip[16];    /* printer IPv4, e.g. "192.168.31.100" */
    char code[16];  /* LAN access code (bblp password) */
    bool valid;     /* both fields are non-empty */
} bmb_pairing_t;

/* Pairing transport. LAN uses ip+code against the printer; CLOUD uses the
 * Bambu account (login token) against Bambu's cloud MQTT broker. */
#define BMB_MODE_LAN 0U
#define BMB_MODE_CLOUD 1U

/* Cloud account credentials and the selected cloud device. token/uid come
 * from the login API; dev_id is the cloud serial used in MQTT topics. */
typedef struct {
    char account[64];               /* email or phone the user typed */
    char token[768];                /* Bambu cloud accessToken (Bearer/MQTT) */
    char uid[32];                   /* account id (MQTT username u_<uid>) */
    char dev_id[64];                /* selected printer's cloud serial */
    char dev_name[48];              /* friendly name for the UI */
    uint8_t region;                 /* bmb_cloud_region_t */
    bool valid;                     /* token + uid + dev_id all present */
} bmb_cloud_pairing_t;

/* Pairing mode, namespace "bambu" key "mode" (0 = lan, 1 = cloud). */
bool bmb_config_mode_load(uint8_t *mode);
bool bmb_config_mode_save(uint8_t mode);

/* Cloud pairing blob, namespace "bambu" keys "cl_*". Load returns false when
 * no cloud pairing has been saved yet. */
bool bmb_config_cloud_load(bmb_cloud_pairing_t *cloud);
bool bmb_config_cloud_save(const bmb_cloud_pairing_t *cloud);

/* UI language, namespace "bambu" key "lang" (0 = zh, 1 = en). Load returns
 * false when nothing was saved yet (caller keeps its default). */
bool bmb_config_lang_load(uint8_t *lang);
bool bmb_config_lang_save(uint8_t lang);

/* Build-time pairing defaults are intentionally empty in the published
 * project: enter the printer's LAN IP and access code on the Settings page
 * after the first boot. Builders may override via CFLAGS or sdkconfig. */
#ifndef BMB_DEFAULT_IP_STR
#define BMB_DEFAULT_IP_STR ""
#endif
#ifndef BMB_DEFAULT_CODE_STR
#define BMB_DEFAULT_CODE_STR ""
#endif

/* Load the saved pairing. On the device this reads NVS namespace "bambu";
 * the host replay build returns the built-in demo values. */
bool bmb_pairing_load(bmb_pairing_t *cfg);

/* Persist the pairing. Returns false when the platform cannot store it (the
 * caller keeps the in-memory copy either way). */
bool bmb_pairing_save(const bmb_pairing_t *cfg);

/* Wi-Fi credentials provisioned by Vibe Mode (sysmeta partition, namespace
 * "wifi"). Returns false when not provisioned yet. */
bool bmb_wifi_creds(char *ssid, size_t ssid_cap, char *password, size_t pass_cap);
