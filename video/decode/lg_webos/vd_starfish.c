#include "common/av_common.h"
#include "common/codecs.h"
#include "filters/filter_internal.h"
#include "filters/f_decoder_wrapper.h"

static struct mp_decoder *create(struct mp_filter *parent,
                                 struct mp_codec_params *codec,
                                 const char *decoder) {
    return NULL;
}

static void add_decoders(struct mp_decoder_list *list)
{
    mp_add_decoder(list, "hevc", "lg_webos_starfish", "LG webOS Starfish");
}

const struct mp_decoder_fns vd_lg_webos_starfish = {
    .create = create,
    .add_decoders = add_decoders
};
