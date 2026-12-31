#include "starfish_bridge.h"

#include <mutex>
#include <starfish-media-pipeline/StarfishMediaAPIs.h>

#include "node.hpp"

extern "C" {
#include "common/msg.h"
#include "misc/json.h"
#include "ta/ta_talloc.h"

#include "webos_util.h"
}

constexpr auto LUNA_GET_CONFIG = "luna://com.webos.service.config/getConfigs";

struct lg_webos_starfish_ctx {
    int platform_code{-1};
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

    std::lock_guard lock(ctx->mutex);

    ctx->api = std::make_unique<StarfishMediaAPIs>();
    ctx->log = mp_log_new(ctx, parent_log, "LG webOS Starfish API");

    {
        Node luna_request;
        luna_request["configNames"] = Node::array({"tv.model.*", "tv.nyx.*"});

        char *req = talloc_strdup(ctx, "");
        json_write(&req, luna_request.to_mpv());

        char *out;
        if (!webos_luna_service_call_sync(LUNA_GET_CONFIG, req, &out)) {
            mp_fatal(ctx->log, "Failed to send webOS Luna Service API call!\n");
            return nullptr;
        }

        mpv_node res;
        json_parse(ctx, &res, &out, MAX_JSON_DEPTH);

        const Node reply(res);
        int platform_code = std::stoi(reply["configs"]["tv.nyx.platformCode"].get<std::string>());

        ctx->platform_code = platform_code;
    }


    mp_info(ctx->log, "Starfish API initialized\n");
    mp_info(ctx->log, "LG webOS Platform Version: %d\n", ctx->platform_code);


    return ctx;
}
