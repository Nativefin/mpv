#pragma once

#ifdef __cplusplus
extern "C" {
#endif

struct mp_log;
struct lg_webos_starfish_ctx;

struct lg_webos_starfish_ctx *lg_webos_init_starfish_ctx(void *parent_ptr, struct mp_log *parent_log);

#ifdef __cplusplus
}
#endif
