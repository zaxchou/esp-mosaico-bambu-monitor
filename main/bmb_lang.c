// SPDX-License-Identifier: Apache-2.0
#include "bmb_lang.h"

#include "bmb_lang_strings.h"

#include <stddef.h>

static bmb_lang_t s_lang = BMB_LANG_ZH;

bmb_lang_t bmb_lang_get(void)
{
    return s_lang;
}

void bmb_lang_set(bmb_lang_t lang)
{
    s_lang = lang == BMB_LANG_EN ? BMB_LANG_EN : BMB_LANG_ZH;
}

const char *bmb_lang_str(int string_id)
{
    if (string_id < 0 || string_id >= BMB_S_COUNT) {
        return "";
    }
    return bmb_lang_strings[string_id][(int)s_lang];
}
