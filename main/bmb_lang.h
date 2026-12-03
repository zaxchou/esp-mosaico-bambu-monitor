// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>

/* UI language. Singletons: the current language is process-wide state owned
 * by the UI task; set it before the first frame or from UI event context. */

typedef enum {
    BMB_LANG_ZH = 0,
    BMB_LANG_EN = 1,
} bmb_lang_t;

#define BMB_LANG_COUNT 2

/* Current language (BMB_LANG_ZH until set). */
bmb_lang_t bmb_lang_get(void);
void bmb_lang_set(bmb_lang_t lang);

/* Localized string for a BMB_S_* id from bmb_lang_strings.h. The pointer
 * stays valid forever; ids come from the generated table. */
const char *bmb_lang_str(int string_id);
