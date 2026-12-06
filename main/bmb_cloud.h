// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>

/* Cloud pairing flow: sign in to the Bambu account, pick the first online
 * printer, persist credentials and switch the transport to cloud MQTT.
 * All network work runs on a dedicated short-lived task on the device; the
 * host replay build advances the same state machine from the UI tick. */

/* Bind the UI's model pointer so pairing progress reaches the UI. */
struct bmb_state;
void bmb_cloud_init(struct bmb_state *model);

/* Start the login flow: account plus an optional password. An empty
 * password requests the email/SMS verification-code path instead. */
void bmb_cloud_pair_start(const char *account, const char *password);

/* Submit the verification code after BMB_CLOUD_CODE_SENT. */
void bmb_cloud_code_submit(const char *code);

/* Host-only: advances the fake pairing state machine from the UI tick. */
#ifndef ESP_PLATFORM
void bmb_cloud_tick(void);
#endif
