#include "starfish_bridge.h"

#include <mutex>
#include <starfish-media-pipeline/StarfishMediaAPIs.h>

extern "C" {
#include "common/msg.h"
#include "ta/ta_talloc.h"
}

struct lg_webos_starfish_ctx {
    int test{1};
    std::mutex mutex{};
    std::unique_ptr<StarfishMediaAPIs> api = nullptr;
    mp_log *log = nullptr;
};

static void destroy_starfish_ctx(void *ctx) {
    static_cast<lg_webos_starfish_ctx*>(ctx)->~lg_webos_starfish_ctx();
}

lg_webos_starfish_ctx *lg_webos_init_starfish_ctx(void *parent_ptr, mp_log *parent_log) {
    void *mem = talloc_zero(parent_ptr, struct lg_webos_starfish_ctx);
    if (!mem) {
        return nullptr;
    }

    auto *ctx = new (mem) lg_webos_starfish_ctx();

    talloc_set_destructor(ctx, destroy_starfish_ctx);

    {
        std::lock_guard lock(ctx->mutex);
        ctx->api = std::make_unique<StarfishMediaAPIs>();
        ctx->log = mp_log_new(ctx, parent_log, "LG webOS Starfish API");
    }

    mp_info(ctx->log, "Starfish API initialized\n");
    mp_info(ctx->log, "*ctx = %p, ctx->api = %p, ctx->mutex = %p, ctx->test = %d\n",
            ctx, ctx->api.get(), &ctx->mutex, ctx->test);

    return ctx;
}
