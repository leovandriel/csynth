#ifndef CSYNTH_FINISH_H
#define CSYNTH_FINISH_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"

/** @see finish_create */
typedef struct
{
    /** @brief Decay of level threshold. */
    double decay;
    /** @brief Current level, subject decay. */
    double level;
    /** @brief Stop evaluating the input below this level. */
    double threshold;
} FinishContext;

static double finish_eval(CS_UNUSED size_t count, CS_UNUSED Gen **args, Eval *eval, void *context_)
{
    FinishContext *context = (FinishContext *)context_;
    if (context->level < context->threshold)
    {
        return 0.0;
    }
    double tick = gen_eval(args[0], eval);
    double input = gen_eval(args[1], eval);
    if (!context->decay || eval == NULL || eval->compute_flag)
    {
        context->decay = exp2(tick);
    }
    context->level = fmax(fabs(input), context->level / context->decay);
    return input * context->level;
}

/**
 * @brief Create a function that permanently snaps to zero if extended silence
 * is detected. The function tracks the maximum absolute value of the input
 * signal over time, applying exponential decay to this level. When the level
 * falls below the threshold, the output is permanently set to zero. This helps
 * optimize CPU usage by silencing inactive voices.
 *
 * @param tick Periods per sample, controls how quickly the level decays.
 * @param threshold Cutoff for the decaying peak level.
 * @param input Input signal to monitor and potentially silence.
 * @return Func* Finish function that monitors and silences based on input
 * level.
 */
Func *finish_threshold_create(Func *tick, double threshold, Func *input)
{
    FinishContext initial = {.level = 1.0, .threshold = threshold};
    return func_create(NULL, finish_eval, NULL, NULL, sizeof(FinishContext), &initial, FuncFlagNone, tick, input);
}

/** Finish at -60 dB by default. */
Func *finish_create(Func *tick, Func *input) { return finish_threshold_create(tick, .001, input); }

#endif // CSYNTH_FINISH_H
