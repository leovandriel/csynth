#ifndef CSYNTH_DELAY_H
#define CSYNTH_DELAY_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"

/** @see delay_create */
typedef struct
{
    /** @brief Time delay. */
    double time;
} DelayContext;

static double delay_eval(__U size_t count, Gen **args, Eval *eval, void *context_)
{
    DelayContext *context = (DelayContext *)context_;
    if (context->time >= 1)
    {
        return gen_eval(args[1], eval);
    }
    double tick = gen_eval(args[0], eval);
    if (tick >= 0)
    {
        context->time += tick;
        return 0;
    }

    // Round up to the first sample at or past the offset. Allow one rounding
    // error in the reciprocal when the offset is an exact sample count.
    double frames = ceil(nextafter(-1.0 / tick, 0));
    if (!(frames >= 0 && frames < (double)SIZE_MAX))
    {
        return 0;
    }
    // Initialize oscillators even when the skip starts between updates.
    bool compute = eval && eval->compute_flag;
    if (eval)
    {
        eval->compute_flag = true;
    }
    for (size_t i = 0; i < (size_t)frames; i++)
    {
        gen_eval(args[1], eval);
    }
    if (eval)
    {
        eval->compute_flag = compute;
    }
    context->time = 1;
    return gen_eval(args[1], eval);
}

/**
 * @brief Create function to delay the sampling of an input function.
 *
 * Until the duration function is reached, the output will be 0. After that, the
 * input function will be sampled. Negative delay will skip the first samples,
 * i.e. fast-forward the input. This evaluates all skipped frames on the
 * first call, so keep skips short during live playback.
 *
 * @param tick Periods per sample
 * @param input Input function to delay.
 * @return Func* Delay function.
 */
Func *delay_create(Func *tick, Func *input)
{
    return func_create(NULL, delay_eval, NULL, NULL, sizeof(DelayContext), NULL, FuncFlagNone, tick, input);
}

#endif // CSYNTH_DELAY_H
