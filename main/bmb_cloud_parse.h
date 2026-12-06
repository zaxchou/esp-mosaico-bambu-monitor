// SPDX-License-Identifier: Apache-2.0
#pragma once

// Portable cloud-protocol helpers shared by the ESP transport and the host
// regressions. Everything here is pure C over bmb_json; no network calls.

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bmb_json.h"

// Region selectors. The MQTT username on the cloud broker is "u_<uid>".
#define BMB_CLOUD_MQTT_HOST_CN "cn.mqtt.bambulab.com"
#define BMB_CLOUD_MQTT_HOST_INTL "us.mqtt.bambulab.com"
#define BMB_CLOUD_MQTT_PORT 8883U
#define BMB_CLOUD_API_CN "https://api.bambulab.com.cn"
#define BMB_CLOUD_API_INTL "https://api.bambulab.com"
#define BMB_CLOUD_LOGIN_PATH "/v1/user-service/user/login"
#define BMB_CLOUD_BIND_PATH "/v1/iot-service/api/user/bind"

typedef enum {
    BMB_CLOUD_REGION_CN = 0,
    BMB_CLOUD_REGION_INTL = 1,
} bmb_cloud_region_t;

// Login response: {"accessToken": "...", "uid": "..."} on success, or
// {"loginType": "verifyCode"|"tfa"} when the account needs a second step.
typedef struct {
    bool has_token;                 // accessToken + uid are present
    bool needs_code;                // loginType == "verifyCode"
    bool needs_tfa;                 // loginType == "tfa"
    char token[768];                // Bearer token for API calls
    char uid[32];                   // numeric account id (MQTT username u_<uid>)
} bmb_cloud_login_t;

// Device list (bind endpoint): pick the first online printer.
typedef struct {
    char dev_id[64];                // cloud serial used in MQTT topics
    char name[48];                  // dev_product_name or dev_model_name
} bmb_cloud_device_t;

// ---------------------------------------------------------------------------
// Implementations (header-only so the native suite can include it directly).
// ---------------------------------------------------------------------------

#ifdef BMB_CLOUD_PARSE_IMPLEMENTATION

#include <stdio.h>
#include <string.h>

static inline bool bmb_cloud_copy_str(bmb_json_span_t value, char *out,
                                      size_t cap)
{
    return bmb_json_string_copy(value, out, cap) != (size_t)-1;
}

static inline bool bmb_cloud_api_host(bmb_cloud_region_t region, char *out,
                                      size_t cap)
{
    const char *host = region == BMB_CLOUD_REGION_CN ? BMB_CLOUD_API_CN
                                                     : BMB_CLOUD_API_INTL;
    if (strlen(host) + 1U > cap) return false;
    strcpy(out, host);
    return true;
}

static inline bool bmb_cloud_mqtt_host(bmb_cloud_region_t region, char *out,
                                       size_t cap)
{
    const char *host = region == BMB_CLOUD_REGION_CN ? BMB_CLOUD_MQTT_HOST_CN
                                                     : BMB_CLOUD_MQTT_HOST_INTL;
    if (strlen(host) + 1U > cap) return false;
    strcpy(out, host);
    return true;
}

static inline bool bmb_cloud_mqtt_username(const char *uid, char *out,
                                           size_t cap)
{
    if (!uid || !uid[0] || cap < 3U) return false;
    size_t used = 0;
    out[used++] = 'u';
    out[used++] = '_';
    size_t name_len = strlen(uid);
    if (used + name_len >= cap) return false;
    memcpy(out + used, uid, name_len);
    used += name_len;
    out[used] = '\0';
    return true;
}

static inline bool bmb_cloud_parse_login(const char *json, size_t len,
                                         bmb_cloud_login_t *out)
{
    if (!json || !out) return false;
    memset(out, 0, sizeof(*out));
    bmb_json_span_t root;
    if (!bmb_json_validate(json, len, &root) || root.p >= root.end ||
        *root.p != '{') {
        return false;
    }
    bmb_json_span_t value;
    if (bmb_json_object_get(root, "accessToken", &value)) {
        bmb_cloud_copy_str(value, out->token, sizeof(out->token));
        out->has_token = out->token[0] != '\0';
    }
    if (bmb_json_object_get(root, "uid", &value)) {
        if (!bmb_cloud_copy_str(value, out->uid, sizeof(out->uid))) {
            uint32_t numeric;
            if (bmb_json_uint32(value, true, &numeric)) {
                snprintf(out->uid, sizeof(out->uid), "%" PRIu32, numeric);
            }
        }
    }
    if (bmb_json_object_get(root, "loginType", &value)) {
        char login_type[16];
        if (bmb_cloud_copy_str(value, login_type, sizeof(login_type))) {
            out->needs_code = strcmp(login_type, "verifyCode") == 0;
            out->needs_tfa = strcmp(login_type, "tfa") == 0;
        }
    }
    out->has_token = out->has_token && out->uid[0] != '\0';
    return true;
}

static inline bool bmb_cloud_parse_devices(const char *json, size_t len,
                                           bmb_cloud_device_t *out)
{
    if (!json || !out) return false;
    memset(out, 0, sizeof(*out));
    bmb_json_span_t root;
    if (!bmb_json_validate(json, len, &root)) return false;
    bmb_json_span_t devices;
    if (!bmb_json_object_get(root, "devices", &devices) ||
        devices.p >= devices.end || *devices.p != '[') {
        return false;
    }
    bmb_json_span_t cursor, entry;
    if (!bmb_json_array_begin(devices, &cursor)) return false;
    while (bmb_json_array_next(&cursor, &entry)) {
        if (entry.p >= entry.end || *entry.p != '{') continue;
        bmb_json_span_t online;
        bool is_online = false;
        if (bmb_json_object_get(entry, "online", &online)) {
            if (online.end - online.p == 4 && memcmp(online.p, "true", 4) == 0) {
                is_online = true;
            } else {
                char flag[8] = {0};
                if (bmb_cloud_copy_str(online, flag, sizeof(flag))) {
                    is_online = strcmp(flag, "true") == 0 || strcmp(flag, "1") == 0;
                }
            }
        }
        if (!is_online) continue;
        bmb_json_span_t field;
        if (bmb_json_object_get(entry, "dev_id", &field) &&
            !bmb_cloud_copy_str(field, out->dev_id, sizeof(out->dev_id))) {
            continue;
        }
        if (!out->dev_id[0]) continue;
        if (bmb_json_object_get(entry, "dev_product_name", &field)) {
            bmb_cloud_copy_str(field, out->name, sizeof(out->name));
        }
        if (!out->name[0] &&
            bmb_json_object_get(entry, "dev_model_name", &field)) {
            bmb_cloud_copy_str(field, out->name, sizeof(out->name));
        }
        if (!out->name[0]) {
            /* Name falls back to the serial; snprintf truncation is bounded
             * by construction (dev_id up to 63 bytes, name 47 + NUL), which
             * GCC cannot prove across struct fields — copy bounded instead. */
            size_t copy = strlen(out->dev_id);
            if (copy >= sizeof(out->name)) copy = sizeof(out->name) - 1U;
            memcpy(out->name, out->dev_id, copy);
            out->name[copy] = '\0';
        }
        return true;
    }
    return false;
}

static inline bool bmb_cloud_topic(const char *dev_id, const char *suffix,
                                   char *out, size_t cap)
{
    if (!dev_id || !dev_id[0] || !suffix) return false;
    int n = snprintf(out, cap, "device/%s/%s", dev_id, suffix);
    return n > 0 && (size_t)n < cap;
}

#endif // BMB_CLOUD_PARSE_IMPLEMENTATION
