#ifndef CSYNTH_TANH_H
#define CSYNTH_TANH_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"

/** @see tanh_create */
typedef struct
{
    /** @brief Cached output value. */
    double output;
} TanhContext;

static double tanh_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context_)
{
    TanhContext *context = (TanhContext *)context_;
    double angle = gen_eval(args[0], eval);
    if (eval == NULL || eval->compute_flag)
    {
        context->output = tanh(angle);
    }
    return context->output;
}

/**
 * @brief Control rate. Read the input each sample and hold tanh(input)
 * between compute ticks. Without an Eval, compute on every call.
 */
Func *tanh_create(Func *angle)
{
    return func_create(NULL, tanh_eval, NULL, NULL, sizeof(TanhContext), NULL, FuncFlagNone, angle);
}

static double tanh_fast_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    double x = gen_eval(args[0], eval);
    // This odd rational curve reaches ±1 with zero slope at ±3.
    if (x >= 3)
    {
        return 1;
    }
    if (x <= -3)
    {
        return -1;
    }
    double square = x * x;
    return x * (27 + square) / (27 + 9 * square);
}

/** @brief Audio rate. Approximate tanh on every sample for soft clipping. */
Func *tanh_fast_create(Func *input)
{
    return func_create(NULL, tanh_fast_eval, NULL, NULL, 0, NULL, FuncFlagNone, input);
}

#endif // CSYNTH_TANH_H
