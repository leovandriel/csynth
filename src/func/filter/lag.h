#ifndef CSYNTH_LAG_H
#define CSYNTH_LAG_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"

/** Move a fraction of the remaining distance to the input on each sample. */
static double lag_step(double last, double input, double rise, double fall)
{
    return math_lerp(last, input, input > last ? rise : fall);
}

typedef struct
{
    double output, rise, fall;
    bool ready;
} LagContext;

static double lag_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    LagContext *lag = context;
    double tick = fabs(gen_eval(args[0], eval));
    double rise = gen_eval(args[1], eval);
    double fall = gen_eval(args[2], eval);
    double input = gen_eval(args[3], eval);
    if (!lag->ready || !eval || eval->compute_flag)
    {
        lag->rise = rise > 0 ? -expm1(-tick / rise) : 1;
        lag->fall = fall > 0 ? -expm1(-tick / fall) : 1;
        lag->ready = true;
    }
    lag->output = lag_step(lag->output, input, lag->rise, lag->fall);
    return lag->output;
}

/** Smooth a signal starting at zero. After one rise or fall time, 1/e of
 * the distance remains. Nonpositive times follow immediately. Tick is in
 * seconds per sample. Update coefficients at control rate and the signal
 * at audio rate, including the first sample after a reset. */
Func *lag_create(Func *tick, Func *rise, Func *fall, Func *input)
{
    return func_create(NULL, lag_eval, NULL, NULL, sizeof(LagContext), NULL, FuncFlagNone, tick, rise, fall, input);
}

#endif // CSYNTH_LAG_H
