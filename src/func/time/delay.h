#ifndef CSYNTH_DELAY_H
#define CSYNTH_DELAY_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../gen/const.h"
#include "../op/inv.h"

/** @see delay_create */
typedef struct
{
    /** @brief Time delay. */
    double time;
} DelayContext;

static double delay_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    DelayContext *context = (DelayContext *)context_;
    if (context->time >= 1)
    {
        return gen_eval(args[2], eval);
    }
    // A zero duration starts immediately, even when the clock is stopped.
    double tick = gen_eval(args[0], eval);
    double duration = gen_eval(args[1], eval);
    if (duration == 0)
    {
        context->time = 1;
        return gen_eval(args[2], eval);
    }
    tick *= inv_value(duration);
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
        gen_eval(args[2], eval);
    }
    if (eval)
    {
        eval->compute_flag = compute;
    }
    context->time = 1;
    return gen_eval(args[2], eval);
}

/** A duration in units of the supplied clock. Zero starts immediately. */
Func *delay_duration_create(Func *tick, Func *duration, Func *input)
{
    return func_create(NULL, delay_eval, NULL, NULL, sizeof(DelayContext), NULL, FuncFlagNone, tick, duration, input);
}

/**
 * @brief Create a function to delay the sampling of an input function.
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
    return delay_duration_create(tick, const_create(1), input);
}

#endif // CSYNTH_DELAY_H
