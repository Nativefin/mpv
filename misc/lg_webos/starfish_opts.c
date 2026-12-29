#include "options/m_option.h"

struct lg_webos_starfish_opts {
    char *app_id;
    char *window_id;
};

#define OPT_BASE_STRUCT struct lg_webos_starfish_opts

const struct m_sub_options lg_webos_starfish_conf = {
    .opts = (const m_option_t[]) {
        {.name = "app-id", OPT_STRING(app_id)},
        {.name = "window-id", OPT_STRING(window_id)},
        {0}
    },
    .size = sizeof(struct lg_webos_starfish_opts),
    .defaults = &(const struct lg_webos_starfish_opts){
        .app_id = NULL,
        .window_id = NULL,
    },
};
