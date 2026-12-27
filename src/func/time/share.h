#ifndef CSYNTH_SHARE_H
#define CSYNTH_SHARE_H

#include "../../core/func.h"

static double share_eval(__U size_t count, __U Gen **args, __U Eval *eval, void *context)
{
    return *(double *)context;
}

/**
 * Run the input once per frame on the sampler's clock. Reuse the returned
 * function to hear the same sample in every branch, even across channels.
 * The source keeps playing through rests and resets of its readers.
 *
 * Sharing requires a sampler. Standalone gen_create cannot run a shared input.
 * Put pitch, loops and skips inside share to change the source. A skip
 * outside advances only the reader, which sees the same sample throughout
 * that frame. Offline FFT convolution needs future samples, so share its
 * output. All arguments to offline FFT convolution must be unshared.
 */
Func *share_create(Func *input)
{
    return func_create(NULL, share_eval, NULL, NULL, 0, NULL, FuncFlagShared | FuncFlagSkipReset, input);
}

#endif // CSYNTH_SHARE_H
