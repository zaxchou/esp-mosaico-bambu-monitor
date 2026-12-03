// SPDX-License-Identifier: Apache-2.0
// Native regression for the language table: coverage, defaults, switching.
#include "bmb_lang.h"
#include "bmb_lang_strings.h"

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
    /* Every id resolves to a non-empty string in every language. */
    for (int id = 0; id < BMB_S_COUNT; ++id) {
        for (int lang = 0; lang < BMB_LANG_COUNT; ++lang) {
            bmb_lang_set((bmb_lang_t)lang);
            const char *text = bmb_lang_str(id);
            CHECK(text != NULL);
            CHECK(text[0] != '\0');
        }
    }
    CHECK(BMB_S_COUNT > 64); /* the scene binds a large vocabulary */

    /* Defaults and switching. */
    bmb_lang_set(BMB_LANG_ZH);
    CHECK(bmb_lang_get() == BMB_LANG_ZH);
    CHECK(strcmp(bmb_lang_str(BMB_S_PAUSE), "暂停") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_ST_RUNNING), "打印中") == 0);
    bmb_lang_set(BMB_LANG_EN);
    CHECK(bmb_lang_get() == BMB_LANG_EN);
    CHECK(strcmp(bmb_lang_str(BMB_S_PAUSE), "Pause") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_ST_RUNNING), "Printing") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_NO_RESPONSE),
                "No response from printer") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_ETA_CLOCK), "  ETA %02d:%02d") == 0);

    /* Out-of-range ids are inert; invalid enum values clamp back to zh. */
    CHECK(strcmp(bmb_lang_str(-1), "") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_COUNT), "") == 0);
    bmb_lang_set((bmb_lang_t)7);
    CHECK(bmb_lang_get() == BMB_LANG_ZH);

    /* zh canonical control-status strings stay byte-identical to the model
     * (bmb_ui.c maps them by strcmp; a mismatch would silently show zh in EN). */
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_SENDING), "发送中") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_CANCELED), "已取消") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_DISCONNECTED), "连接已断开") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_CONN_FAILED), "连接失败") == 0);
    CHECK(strcmp(bmb_lang_str(BMB_S_CS_REJECTED_GENERIC), "被拒绝，请检查打印机") == 0);

    printf("bmb_lang: %u checks, %u failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
