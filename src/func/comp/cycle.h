#ifndef CSYNTH_CYCLE_H
#define CSYNTH_CYCLE_H

#include "../../core/func.h"
#include "../../core/gen.h"

typedef struct
{
    size_t count;
    size_t index;
    bool played;
} CycleContext;

static double cycle_eval(__U size_t count, Gen **args, Eval *eval, void *context_)
{
    CycleContext *context = context_;
    context->played = true;
    return gen_eval(args[context->index], eval);
}

static void cycle_reset(void *context_, __U const void *initial)
{
    CycleContext *context = context_;
    // A trigger resets before the first note. Unplayed steps stay in place.
    if (context->played)
    {
        context->index = (context->index + 1) % context->count;
        context->played = false;
    }
}

/** @brief Play one input per reset, starting with the first and wrapping around. */
Func *cycle_create(size_t count, Func **inputs)
{
    if (!count || !inputs || count > SIZE_MAX / sizeof(*inputs))
    {
        return error_null(csErrorInvalidArgument);
    }
    for (size_t i = 0; i < count; i++)
    {
        if (!inputs[i])
        {
            return error_null(csErrorInvalidArgument);
        }
    }
    CycleContext initial = {.count = count};
    Func *func = func_create_args(NULL, cycle_eval, NULL, NULL, sizeof(CycleContext), &initial, FuncFlagNone, count, inputs, "input");
    return func_with_reset(func, cycle_reset);
}

#endif // CSYNTH_CYCLE_H
