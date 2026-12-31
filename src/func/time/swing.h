#ifndef CSYNTH_SWING_H
#define CSYNTH_SWING_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"

typedef struct
{
    double beat;
    double offbeat;
    double time;
    double delay;
} SwingContext;

static double swing_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    SwingContext *context = context_;
    if (!eval)
    {
        return gen_eval(args[0], eval);
    }
    double tick = eval->params[EvalParamTempoTick];
    double beat = context->beat, offbeat = context->offbeat;
    context->time += tick;
    if (context->time >= beat || context->time < 0)
    {
        context->time -= beat * floor(context->time / beat);
    }

    // The delay peaks at the offbeat and returns to zero on the next beat.
    // Use its change across the sample, even when we cross either boundary.
    double time = context->time;
    double weight = time < offbeat ? time / offbeat : (beat - time) / (beat - offbeat);
    double delay = (offbeat - beat * .5) * weight;
    eval->params[EvalParamTempoTick] = tick + (context->delay - delay);
    context->delay = delay;
    double output = gen_eval(args[0], eval);
    eval->params[EvalParamTempoTick] = tick;
    return output;
}

/**
 * @brief Place the offbeat at a fraction of each beat, leaving pitch and sustain alone.
 * @param beat Beat duration in seconds before tempo scaling.
 * @param ratio Fraction between 0 and 1, exclusive. Use .5 for straight or 2.0/3 for triplet swing.
 * @param input A rhythm, phrase or entire mix.
 */
Func *swing_(double beat, double ratio, Func *input)
{
    double offbeat = beat * ratio;
    if (!input || !isfinite(beat) || !(offbeat > 0 && offbeat < beat))
    {
        return error_null(csErrorInvalidArgument);
    }
    SwingContext initial = {.beat = beat, .offbeat = offbeat};
    return func_create(NULL, swing_eval, NULL, NULL, sizeof(SwingContext), &initial, FuncFlagNone, input);
}

#endif // CSYNTH_SWING_H
