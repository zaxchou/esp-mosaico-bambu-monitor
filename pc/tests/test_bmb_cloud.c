// SPDX-License-Identifier: Apache-2.0
// Native regression for the cloud-protocol helpers (login/bind parsing,
// region URLs, MQTT username and topics). Pure header-level C, no network.
#define BMB_CLOUD_PARSE_IMPLEMENTATION
#include "bmb_cloud_parse.h"

#include <stdio.h>
#include <string.h>

static unsigned checks, failures;

#define CHECK(expression) do { \
    ++checks; \
    if (!(expression)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        ++failures; \
    } \
} while (0)

int main(void)
{
    char host[64], user[48], topic[96];

    /* Region-specific hosts and the u_<uid> MQTT username. */
    CHECK(bmb_cloud_mqtt_host(BMB_CLOUD_REGION_CN, host, sizeof(host)));
    CHECK(strcmp(host, BMB_CLOUD_MQTT_HOST_CN) == 0);
    CHECK(bmb_cloud_api_host(BMB_CLOUD_REGION_CN, host, sizeof(host)));
    CHECK(strcmp(host, BMB_CLOUD_API_CN) == 0);
    CHECK(strstr(BMB_CLOUD_API_CN, ".cn") != NULL);
    CHECK(bmb_cloud_mqtt_host(BMB_CLOUD_REGION_INTL, host, sizeof(host)));
    CHECK(strcmp(host, BMB_CLOUD_MQTT_HOST_INTL) == 0);
    CHECK(bmb_cloud_api_host(BMB_CLOUD_REGION_INTL, host, sizeof(host)));
    CHECK(strstr(BMB_CLOUD_API_INTL, ".cn") == NULL);
    CHECK(bmb_cloud_mqtt_username("42", user, sizeof(user)));
    CHECK(strcmp(user, "u_42") == 0);
    CHECK(!bmb_cloud_mqtt_username("", user, sizeof(user)));
    CHECK(!bmb_cloud_mqtt_username("42", user, 4));

    /* Login: direct token. */
    {
        const char *payload =
            "{\"accessToken\":\"tok1\",\"uid\":\"1234567890\"}";
        bmb_cloud_login_t login;
        CHECK(bmb_cloud_parse_login(payload, strlen(payload), &login));
        CHECK(login.has_token);
        CHECK(!login.needs_code && !login.needs_tfa);
        CHECK(strcmp(login.token, "tok1") == 0);
        CHECK(strcmp(login.uid, "1234567890") == 0);
    }
    /* Login: numeric uid falls back through the integer path. */
    {
        const char *payload = "{\"accessToken\":\"t\",\"uid\":42}";
        bmb_cloud_login_t login;
        CHECK(bmb_cloud_parse_login(payload, strlen(payload), &login));
        CHECK(login.has_token && strcmp(login.uid, "42") == 0);
    }
    /* Login: verifyCode challenge. */
    {
        const char *payload = "{\"loginType\":\"verifyCode\"}";
        bmb_cloud_login_t login;
        CHECK(bmb_cloud_parse_login(payload, strlen(payload), &login));
        CHECK(!login.has_token && login.needs_code && !login.needs_tfa);
    }
    /* Login: tfa challenge and unknown garbage are recognized shapes. */
    {
        bmb_cloud_login_t login;
        CHECK(bmb_cloud_parse_login("{\"loginType\":\"tfa\"}", 19, &login));
        CHECK(login.needs_tfa && !login.has_token);
        CHECK(bmb_cloud_parse_login("[1,2]", 5, &login) == false);
        CHECK(!bmb_cloud_parse_login("{broken", 7, &login) || !login.has_token);
    }

    /* Device list: first ONLINE printer wins; offline and non-printer
     * entries are skipped; product name preferred over model name. */
    {
        const char *payload =
            "{\"message\":\"success\",\"devices\":["
            "{\"dev_id\":\"OFFLINE01\",\"online\":false,"
            " \"dev_model_name\":\"C12\",\"dev_product_name\":\"P1S\"},"
            "{\"dev_id\":\"SERIAL123\",\"online\":true,"
            " \"dev_model_name\":\"C12\",\"dev_product_name\":\"H2D\"}]}";
        bmb_cloud_device_t device;
        CHECK(bmb_cloud_parse_devices(payload, strlen(payload), &device));
        CHECK(strcmp(device.dev_id, "SERIAL123") == 0);
        CHECK(strcmp(device.name, "H2D") == 0);
    }
    /* No online printer -> false. */
    {
        const char *payload =
            "{\"devices\":[{\"dev_id\":\"X\",\"online\":false}]}";
        bmb_cloud_device_t device;
        CHECK(!bmb_cloud_parse_devices(payload, strlen(payload), &device));
    }
    /* String "true"/"1" online flags and model-name fallback. */
    {
        const char *payload =
            "{\"devices\":[{\"dev_id\":\"S2\",\"online\":\"1\","
            " \"dev_model_name\":\"C11\"}]}";
        bmb_cloud_device_t device;
        CHECK(bmb_cloud_parse_devices(payload, strlen(payload), &device));
        CHECK(strcmp(device.name, "C11") == 0);
    }
    /* Invalid payload -> false. */
    {
        bmb_cloud_device_t device;
        CHECK(!bmb_cloud_parse_devices("not json", 8, &device));
    }

    /* Topics follow the cloud serial. */
    CHECK(bmb_cloud_topic("SERIAL123", "report", topic, sizeof(topic)));
    CHECK(strcmp(topic, "device/SERIAL123/report") == 0);
    CHECK(bmb_cloud_topic("SERIAL123", "request", topic, sizeof(topic)));
    CHECK(strcmp(topic, "device/SERIAL123/request") == 0);
    CHECK(!bmb_cloud_topic("", "report", topic, sizeof(topic)));

    printf("bmb_cloud: %u checks, %u failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
