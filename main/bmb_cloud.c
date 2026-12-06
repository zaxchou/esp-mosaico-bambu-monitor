// SPDX-License-Identifier: Apache-2.0
// Cloud pairing flow. The network half lives on a short-lived worker task
// (device) or a tick-driven fake (host replay); model writes stay under the
// global lock and transport restart goes through bmb_link_restart.
#include "bmb_cloud.h"

#define BMB_CLOUD_PARSE_IMPLEMENTATION
#include "bmb_cloud_parse.h"
#include "bmb_config.h"
#include "bmb_link.h"
#include "bmb_state.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CLOUD_TASK_STACK 8192
#define CLOUD_HTTP_TIMEOUT_MS 20000
#endif

#define CLOUD_ACCOUNT_CAP 64
#define CLOUD_SECRET_CAP 128
#define CLOUD_RESPONSE_CAP 8192

typedef struct {
    char account[CLOUD_ACCOUNT_CAP];
    char secret[CLOUD_SECRET_CAP]; /* password (first POST) or code (second) */
    bool use_code;
} bmb_cloud_job_t;

static bmb_state_t *s_model;
static bmb_cloud_state_t s_state = BMB_CLOUD_IDLE;
static char s_account[CLOUD_ACCOUNT_CAP];
static uint8_t s_region = BMB_CLOUD_REGION_CN;
#ifdef ESP_PLATFORM
static TaskHandle_t s_task;
#else
static unsigned s_fake_ticks;
static bmb_cloud_job_t s_fake_job;
static bool s_fake_job_valid;
#endif

void bmb_cloud_init(struct bmb_state *model)
{
    s_model = (bmb_state_t *)model;
}

static void report(bmb_cloud_state_t state)
{
    s_state = state;
    if (s_model) {
        bmb_state_lock();
        s_model->cloud_state = (uint8_t)state;
        bmb_state_unlock();
    }
}

static void set_account(const char *account)
{
    snprintf(s_account, sizeof(s_account), "%s", account ? account : "");
}

static void finish_pairing(const bmb_cloud_login_t *login)
{
    bmb_cloud_device_t device;
    bmb_cloud_pairing_t cloud = {
        .region = s_region,
        .valid = true,
    };

#ifdef ESP_PLATFORM
    char api_host[64];
    char url[160];
    char bearer[900];
    char response[CLOUD_RESPONSE_CAP];
    int status = 0;
    if (!bmb_cloud_api_host((bmb_cloud_region_t)s_region, api_host,
                            sizeof(api_host))) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    snprintf(url, sizeof(url), "%s%s", api_host, BMB_CLOUD_BIND_PATH);
    snprintf(bearer, sizeof(bearer), "Bearer %s", login->token);
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 20000,
        .buffer_size = 8192,
        .buffer_size_tx = 2048,
        .method = HTTP_METHOD_GET,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    esp_http_client_set_header(client, "Authorization", bearer);
    esp_http_client_set_header(client, "Accept", "application/json");
    if (esp_http_client_open(client, 0) != ESP_OK ||
        esp_http_client_fetch_headers(client) < 0) {
        esp_http_client_cleanup(client);
        report(BMB_CLOUD_NONET);
        return;
    }
    status = esp_http_client_get_status_code(client);
    int read_total = esp_http_client_read_response(client, response,
                                                   (int)sizeof(response) - 1);
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    if (read_total < 0 || status != 200) {
        report(BMB_CLOUD_NONET);
        return;
    }
    if (!bmb_cloud_parse_devices(response, strlen(response), &device)) {
        report(BMB_CLOUD_NOPRINTER);
        return;
    }
    snprintf(cloud.token, sizeof(cloud.token), "%s", login->token);
    snprintf(cloud.uid, sizeof(cloud.uid), "%s", login->uid);
#else
    /* Host replay fake pairs a canned cloud printer. */
    snprintf(device.dev_id, sizeof(device.dev_id), "CLOUDSERIAL01");
    snprintf(device.name, sizeof(device.name), "CloudPrinter");
    snprintf(cloud.token, sizeof(cloud.token), "sim-token");
    snprintf(cloud.uid, sizeof(cloud.uid), "%s", login->uid);
#endif

    snprintf(cloud.account, sizeof(cloud.account), "%s", s_account);
    snprintf(cloud.dev_id, sizeof(cloud.dev_id), "%s", device.dev_id);
    snprintf(cloud.dev_name, sizeof(cloud.dev_name), "%s", device.name);
    bmb_config_cloud_save(&cloud);
    bmb_config_mode_save(BMB_MODE_CLOUD);
    report(BMB_CLOUD_OK);
    if (s_model) bmb_link_restart(s_model);
}

static void run_job(const bmb_cloud_job_t *job)
{
    char api_host[64];
    char url[192];
    char response[CLOUD_RESPONSE_CAP];
    int status = 0;
    size_t response_len = 0;

    if (!bmb_cloud_api_host((bmb_cloud_region_t)s_region, api_host,
                            sizeof(api_host))) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    snprintf(url, sizeof(url), "%s%s", api_host, BMB_CLOUD_LOGIN_PATH);

    char body[256];
    bmb_cloud_login_t login;
    if (job->use_code) {
        snprintf(body, sizeof(body), "{\"account\":\"%s\",\"code\":\"%s\"}",
                 job->account, job->secret);
    } else {
        snprintf(body, sizeof(body),
                 "{\"account\":\"%s\",\"password\":\"%s\",\"apiError\":\"\"}",
                 job->account, job->secret);
    }

#ifdef ESP_PLATFORM
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 20000,
        .buffer_size = 4096,
        .buffer_size_tx = 2048,
        .method = HTTP_METHOD_POST,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        report(BMB_CLOUD_NONET);
        return;
    }
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Accept", "application/json");
    const int body_len = (int)strlen(body);
    if (esp_http_client_open(client, body_len) != ESP_OK) {
        esp_http_client_cleanup(client);
        report(BMB_CLOUD_NONET);
        return;
    }
    esp_http_client_fetch_headers(client);
    status = esp_http_client_get_status_code(client);
    int read_total = esp_http_client_read_response(client, response,
                                                   (int)sizeof(response) - 1);
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    if (read_total < 0) {
        report(BMB_CLOUD_NONET);
        return;
    }
    response[read_total] = '\0';
    response_len = (size_t)read_total;
#else
    /* Host replay fake: the secret doubles as the scenario selector.
     * "badpwd" -> password rejected, "badcode" -> code rejected, anything
     * else -> a verifyCode challenge on the first POST and success on the
     * code POST, pairing the canned cloud printer. */
    if (!job->use_code && strstr(job->secret, "badpwd")) {
        report(BMB_CLOUD_BADPWD);
        return;
    }
    if (job->use_code && strstr(job->secret, "badcode")) {
        report(BMB_CLOUD_BADCODE);
        return;
    }
    if (!job->use_code) {
        response_len = (size_t)snprintf(
            response, sizeof(response), "{\"loginType\":\"verifyCode\"}");
        (void)status;
    } else {
        response_len = (size_t)snprintf(
            response, sizeof(response),
            "{\"accessToken\":\"sim-token\",\"uid\":\"42\"}");
    }
#endif

    if (!bmb_cloud_parse_login(response, response_len, &login)) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    if (login.has_token) {
        finish_pairing(&login);
        return;
    }
    if (login.needs_tfa) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    if (login.needs_code && !job->use_code) {
        /* Ask the cloud to email/SMS the verification code; the user then
         * submits it as a new code job (no password involved). */
        char code_url[192];
        char code_body[160];
        snprintf(code_body, sizeof(code_body),
                 "{\"account\":\"%s\",\"type\":\"codeLogin\"}", job->account);
        snprintf(code_url, sizeof(code_url), "%s%s", api_host,
                 "/v1/user-service/user/sendemail/code");
#ifdef ESP_PLATFORM
        esp_http_client_config_t config = {
            .url = code_url,
            .timeout_ms = 20000,
            .buffer_size = 2048,
            .method = HTTP_METHOD_POST,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (!client) {
            report(BMB_CLOUD_NONET);
            return;
        }
        esp_http_client_set_header(client, "Content-Type", "application/json");
        const int code_len = (int)strlen(code_body);
        if (esp_http_client_open(client, code_len) != ESP_OK ||
            esp_http_client_write(client, code_body, code_len) < 0 ||
            esp_http_client_fetch_headers(client) < 0) {
            esp_http_client_cleanup(client);
            report(BMB_CLOUD_NONET);
            return;
        }
        char code_response[256];
        int code_read = esp_http_client_read_response(client, code_response,
                                                      (int)sizeof(code_response) - 1);
        esp_http_client_close(client);
        esp_http_client_cleanup(client);
        if (code_read < 0) {
            report(BMB_CLOUD_NONET);
            return;
        }
#endif
        report(BMB_CLOUD_CODE_SENT);
        return;
    }
    if (job->use_code) {
        report(BMB_CLOUD_BADCODE);
        return;
    }
    report(BMB_CLOUD_BADPWD);
}

#ifdef ESP_PLATFORM

static void cloud_task(void *arg)
{
    bmb_cloud_job_t *job = (bmb_cloud_job_t *)arg;
    run_job(job);
    free(job);
    s_task = NULL;
    vTaskDelete(NULL);
}

static void start_job(const bmb_cloud_job_t *job)
{
    if (s_task) return;
    bmb_cloud_job_t *copy = malloc(sizeof(*copy));
    if (!copy) {
        report(BMB_CLOUD_FAILED);
        return;
    }
    *copy = *job;
    if (xTaskCreate(cloud_task, "bmb_cloud", CLOUD_TASK_STACK, copy, 4,
                    &s_task) != pdPASS) {
        free(copy);
        s_task = NULL;
        report(BMB_CLOUD_FAILED);
    }
}

#endif // ESP_PLATFORM

void bmb_cloud_pair_start(const char *account, const char *password)
{
    if (!account || !account[0] || !password) return;  /* password may be "" */

    if (s_state == BMB_CLOUD_LOGGING || s_state == BMB_CLOUD_CODE_SENT) return;
    set_account(account);
#ifndef ESP_PLATFORM
    s_fake_ticks = 0;
#endif
    report(BMB_CLOUD_LOGGING);
    bmb_cloud_job_t job = {
        .use_code = false,
    };
    snprintf(job.account, sizeof(job.account), "%s", account);
    snprintf(job.secret, sizeof(job.secret), "%s", password);
#ifdef ESP_PLATFORM
    start_job(&job);
#else
    s_fake_job = job;
    s_fake_job_valid = true;
#endif
}

void bmb_cloud_code_submit(const char *code)
{
    if (s_state != BMB_CLOUD_CODE_SENT || !code || !code[0]) return;
    report(BMB_CLOUD_LOGGING);
    bmb_cloud_job_t job = {
        .use_code = true,
    };
    snprintf(job.account, sizeof(job.account), "%s", s_account);
    snprintf(job.secret, sizeof(job.secret), "%s", code);
#ifdef ESP_PLATFORM
    start_job(&job);
#else
    s_fake_job = job;
    s_fake_job_valid = true;
#endif
}

#ifndef ESP_PLATFORM
void bmb_cloud_tick(void)
{
    if (s_state != BMB_CLOUD_LOGGING) {
        s_fake_ticks = 0;
        return;
    }
    ++s_fake_ticks;
    if (s_fake_ticks < 5) return;
    s_fake_ticks = 0;
    if (s_fake_job_valid) {
        bmb_cloud_job_t job = s_fake_job;
        s_fake_job_valid = false;
        run_job(&job);
    }
}
#endif
