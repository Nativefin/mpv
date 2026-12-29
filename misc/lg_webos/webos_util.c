#include <stdbool.h>
#include <webos-helpers/libhelpers.h>

#include "misc/thread_tools.h"
#include "ta/ta_talloc.h"

#include "webos_util.h"

static bool luna_callback(LSHandle *sh, LSMessage *reply, void *ctx) {
    struct mp_waiter *waiter = ((HContext *)ctx)->userdata;

    char *output = talloc_strdup(NULL, HLunaServiceMessage(reply));
    mp_waiter_wakeup(waiter, (uintptr_t)output);

    return false;
}

bool webos_luna_service_call_sync(const char *uri, const char *payload, char **out) {
    struct mp_waiter waiter = MP_WAITER_INITIALIZER;

    HContext context = {
        .callback = luna_callback,
        .userdata = &waiter,
        .multiple = false,
        .pub = true,
    };

    int ret = HLunaServiceCall(uri, payload, &context);
    if (ret != 0) {
        mp_waiter_wakeup(&waiter, 0);
        mp_waiter_wait(&waiter);

        *out = talloc_asprintf(NULL, "%d", ret);
        return false;
    }

    *out = (char *)mp_waiter_wait(&waiter);

    return true;
}