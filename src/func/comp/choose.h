#ifndef CSYNTH_CHOOSE_H
#define CSYNTH_CHOOSE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/random.h"

typedef struct
{
    Random random;
    size_t index;
    bool chosen;
} ChooseContext;

static double choose_eval(size_t count, Gen **args, Eval *eval, void *context_)
{
    ChooseContext *context = context_;
    if (!context->chosen)
    {
        // random_uniform includes 1.0, which belongs to the last input.
        size_t index = (size_t)(random_uniform(&context->random) * (double)count);
        context->index = index < count ? index : count - 1;
        context->chosen = true;
    }
    return gen_eval(args[context->index], eval);
}

static void choose_reset(void *context_, __U const void *initial)
{
    ChooseContext *context = context_;
    // Draw on the next evaluation so silent branches don't consume choices.
    context->chosen = false;
}

/** @brief Pick an input on first use and after each reset. Repeats are allowed. */
Func *choose_create(size_t seed, size_t count, Func **inputs)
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
    ChooseContext initial = {.random = random_create(seed)};
    Func *func = func_create_args(NULL, choose_eval, NULL, NULL, sizeof(ChooseContext), &initial, FuncFlagNone, count, inputs, "input");
    return func_with_reset(func, choose_reset);
}

#endif // CSYNTH_CHOOSE_H
